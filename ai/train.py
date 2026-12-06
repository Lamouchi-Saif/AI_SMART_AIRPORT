"""Train, evaluate and export the two AI models of Node B (AI Service).

Model 1 - occupancy regressor : predicts the real gate occupancy duration.
Model 2 - connection-risk classifier : probability that a connecting group
          misses its next flight (used for AI-assisted prioritisation).
Outputs: ai/models/*.joblib, reports/evidence/ai_metrics.json, figures.
"""
import json, time, pathlib
import joblib
import numpy as np
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from sklearn.model_selection import train_test_split, cross_val_score, KFold
from sklearn.ensemble import RandomForestRegressor, RandomForestClassifier
from sklearn.linear_model import LinearRegression, LogisticRegression
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
from sklearn.metrics import (mean_absolute_error, mean_squared_error, r2_score,
                             accuracy_score, precision_score, recall_score,
                             f1_score, roc_auc_score, confusion_matrix, roc_curve)
from generate_dataset import FEATURES_OCC, FEATURES_RISK, scheduled_turnaround

ROOT = pathlib.Path(__file__).resolve().parents[1]
FIG = ROOT / "reports/figures/ai"; FIG.mkdir(parents=True, exist_ok=True)
EVD = ROOT / "reports/evidence"; EVD.mkdir(parents=True, exist_ok=True)
MOD = ROOT / "ai/models"; MOD.mkdir(parents=True, exist_ok=True)
SEED = 42
BLUE, ORANGE = "#257de0", "#f47230"   # categorical slots 1-2 (validated palette)


def latency_ms(fn, x, n=300):
    for _ in range(20):
        fn(x)
    t = []
    for _ in range(n):
        s = time.perf_counter(); fn(x); t.append((time.perf_counter() - s) * 1e3)
    t = np.array(t)
    return {"mean": float(t.mean()), "p50": float(np.percentile(t, 50)),
            "p99": float(np.percentile(t, 99)), "max": float(t.max())}


df = pd.read_csv(ROOT / "ai/data/gate_operations.csv")
m = {"rows": int(len(df)), "seed": SEED}

# ---------------- Model 1: occupancy regression ----------------
X, y = df[FEATURES_OCC], df["occupancy_min"]
Xtr, Xte, ytr, yte = train_test_split(X, y, test_size=0.2, random_state=SEED)
rf = RandomForestRegressor(n_estimators=60, max_depth=12, min_samples_leaf=3,
                           n_jobs=1, random_state=SEED).fit(Xtr, ytr)
lin = LinearRegression().fit(Xtr, ytr)
fixed = scheduled_turnaround(Xte["aircraft_wide"].values)
pred = rf.predict(Xte)
cv = cross_val_score(RandomForestRegressor(n_estimators=60, max_depth=12, min_samples_leaf=3,
                                           random_state=SEED), Xtr, ytr,
                     cv=KFold(5, shuffle=True, random_state=SEED), scoring="neg_mean_absolute_error")


def reg(y_true, y_pred):
    return {"mae": float(mean_absolute_error(y_true, y_pred)),
            "rmse": float(np.sqrt(mean_squared_error(y_true, y_pred))),
            "r2": float(r2_score(y_true, y_pred))}

m["occupancy"] = {
    "train": int(len(Xtr)), "test": int(len(Xte)),
    "random_forest": reg(yte, pred), "linear_regression": reg(yte, lin.predict(Xte)),
    "fixed_turnaround": reg(yte, fixed), "cv_mae_mean": float(-cv.mean()), "cv_mae_std": float(cv.std()),
    "feature_importance": dict(zip(FEATURES_OCC, map(float, rf.feature_importances_))),
    "latency_ms_single": latency_ms(rf.predict, Xte.iloc[[0]]),
    "latency_ms_batch3": latency_ms(rf.predict, Xte.iloc[:3]),
}
# confidence = 1 - normalised spread of the per-tree predictions
per_tree = np.stack([t.predict(Xte.values) for t in rf.estimators_])
conf = np.clip(1 - per_tree.std(0) / np.maximum(per_tree.mean(0), 1) * 4, 0, 1)
abs_err = np.abs(pred - yte.values)
m["occupancy"]["confidence"] = {"mean": float(conf.mean()), "p10": float(np.percentile(conf, 10)),
                                "share_ge_0_60": float((conf >= 0.6).mean()),
                                "mae_conf_ge_0_60": float(abs_err[conf >= 0.6].mean()),
                                "mae_conf_lt_0_60": float(abs_err[conf < 0.6].mean()) if (conf < 0.6).any() else None}
joblib.dump(rf, MOD / "occupancy_rf.joblib", compress=3)

fig, ax = plt.subplots(1, 2, figsize=(11, 4.2))
ax[0].scatter(yte, pred, s=5, alpha=.35, color=BLUE, label="Random Forest")
ax[0].scatter(yte, fixed, s=5, alpha=.15, color=ORANGE, label="Estimation fixe (45/75 min)")
ax[0].plot([30, 150], [30, 150], "k--", lw=1)
ax[0].set(xlabel="Occupation réelle (min)", ylabel="Occupation prédite (min)",
          title="Prédiction de la durée d'occupation (test)")
ax[0].legend(markerscale=3, fontsize=8)
imp = pd.Series(rf.feature_importances_, FEATURES_OCC).sort_values()
ax[1].barh(imp.index, imp.values, color=BLUE)
ax[1].set(title="Importance des variables (Random Forest)", xlabel="Importance")
fig.tight_layout(); fig.savefig(FIG / "occupancy_model.png", dpi=160); plt.close(fig)

# ---------------- Model 2: missed-connection risk ----------------
X, y = df[FEATURES_RISK], df["missed_connection"]
Xtr, Xte, ytr, yte = train_test_split(X, y, test_size=0.2, random_state=SEED, stratify=y)
rfc = RandomForestClassifier(n_estimators=60, max_depth=10, min_samples_leaf=3,
                             class_weight="balanced", n_jobs=1, random_state=SEED).fit(Xtr, ytr)
log = make_pipeline(StandardScaler(), LogisticRegression(max_iter=2000)).fit(Xtr, ytr)
# Logistic regression is kept as the deployed risk model: the label is close to
# linear in the features, and it scores better and runs faster than the forest.
proba = log.predict_proba(Xte)[:, 1]; yp = (proba >= 0.5).astype(int)


def clf(y_true, p):
    yhat = (p >= 0.5).astype(int)
    return {"accuracy": float(accuracy_score(y_true, yhat)), "precision": float(precision_score(y_true, yhat)),
            "recall": float(recall_score(y_true, yhat)), "f1": float(f1_score(y_true, yhat)),
            "roc_auc": float(roc_auc_score(y_true, p))}

m["risk"] = {"train": int(len(Xtr)), "test": int(len(Xte)), "positive_rate": float(y.mean()),
             "selected": "logistic_regression",
             "random_forest": clf(yte, rfc.predict_proba(Xte)[:, 1]), "logistic_regression": clf(yte, proba),
             "confusion_matrix": confusion_matrix(yte, yp).tolist(),
             "latency_ms_single": latency_ms(log.predict_proba, Xte.iloc[[0]]),
             "latency_ms_single_rf": latency_ms(rfc.predict_proba, Xte.iloc[[0]])}
# Scenario rows: [delay, scheduled window, gate distance, security queue, connecting pax]
SCEN = {"TU701_reference (delay 20, queue 120)": [20, 55, 450, 120, 35],
        "TU701_professor (delay 25, queue 150)": [25, 55, 450, 150, 35],
        "TU701_m6 (delay 25, queue 90)": [25, 55, 450, 90, 35],
        "TU702_m6 (delay 5, queue 90)": [5, 45, 300, 90, 20],
        "TU703_m6 (delay 10, queue 90)": [10, 50, 700, 90, 28]}
scen = pd.DataFrame(list(SCEN.values()), columns=FEATURES_RISK)
m["risk"]["scenario"] = dict(zip(SCEN, map(float, log.predict_proba(scen)[:, 1])))
joblib.dump(log, MOD / "connection_risk_lr.joblib")

fig, ax = plt.subplots(1, 2, figsize=(10, 4))
cm = np.array(m["risk"]["confusion_matrix"])
ax[0].imshow(cm, cmap="Blues")
for (i, j), v in np.ndenumerate(cm):
    ax[0].text(j, i, str(v), ha="center", va="center", color="white" if v > cm.max() / 2 else "black")
ax[0].set(xticks=[0, 1], yticks=[0, 1], xticklabels=["réussie", "manquée"], yticklabels=["réussie", "manquée"],
          xlabel="Prédit", ylabel="Réel", title="Matrice de confusion (risque)")
for name, p, c in [("Régression logistique (retenue)", proba, BLUE), ("Random Forest", rfc.predict_proba(Xte)[:, 1], ORANGE)]:
    fpr, tpr, _ = roc_curve(yte, p); ax[1].plot(fpr, tpr, color=c, label=f"{name} (AUC={roc_auc_score(yte, p):.3f})")
ax[1].plot([0, 1], [0, 1], "k--", lw=1); ax[1].legend(fontsize=8)
ax[1].set(xlabel="Taux de faux positifs", ylabel="Taux de vrais positifs", title="Courbe ROC")
fig.tight_layout(); fig.savefig(FIG / "risk_model.png", dpi=160); plt.close(fig)

(EVD / "ai_metrics.json").write_text(json.dumps(m, indent=2))
print(json.dumps(m, indent=2))
