"""Aggregates reports/evidence/* into summary.json and draws the report figures."""
import csv, glob, json, pathlib, statistics as st
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[1]
EV, FIG = ROOT / "reports/evidence", ROOT / "reports/figures"
C = ["#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17"]   # categorical slots, fixed order
INK, MUTED, GRID, CRIT = "#191919", "#666666", "#e6e6e6", "#c62828"
plt.rcParams.update({"font.size": 9, "axes.edgecolor": MUTED, "axes.labelcolor": INK, "text.color": INK,
                     "xtick.color": MUTED, "ytick.color": MUTED, "axes.spines.top": False,
                     "axes.spines.right": False, "axes.grid": True, "grid.color": GRID, "grid.linewidth": .6,
                     "axes.axisbelow": True, "legend.frameon": False, "axes.titlesize": 10,
                     "axes.titleweight": "bold", "savefig.dpi": 170, "figure.dpi": 100})


def rows(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f))


def save(fig, name):
    out = FIG / name
    out.parent.mkdir(parents=True, exist_ok=True)
    fig.tight_layout()
    fig.savefig(out)
    plt.close(fig)


S = {}

# ---------------- M4 synchronisation ----------------
sync = rows(EV / "sync_results.csv")
gates = [r for r in sync if r["experiment"] == "gates"]
S["sync"] = {"gates": gates, "buses": [r for r in sync if r["experiment"] == "buses"],
             "safe_trials": sum(int(r["trials"]) for r in gates if r["mode"] != "unsafe"),
             "safe_conflicts": sum(int(r["conflict_trials"]) for r in gates if r["mode"] != "unsafe")}
fig, ax = plt.subplots(1, 2, figsize=(10, 3.6))
un = [r for r in gates if r["mode"] == "unsafe"]
lab = [f'{r["flights"]} vols\n{r["window_us"]} µs' for r in un]
val = [100 * float(r["conflict_rate"]) for r in un]
b = ax[0].bar(lab, val, width=.55, color=C[1])
for rect, v in zip(b, val):
    ax[0].text(rect.get_x() + rect.get_width() / 2, v + 1.5, f"{v:.2f} %".replace(".", ","), ha="center", fontsize=8)
ax[0].set(ylim=(0, 112), ylabel="Essais avec double affectation (%)",
          title="Sans synchronisation : taux de conflit (5 000 essais)")
ax[0].set_xlabel("Requêtes simultanées / durée de la fenêtre critique")
modes = ["unsafe", "mutex", "semaphore", "monitor"]
names = ["Sans\nsynchro", "Mutex", "Sémaphores", "Moniteur\n(Resource Manager)"]
cost = [float(next(r for r in gates if r["mode"] == m and r["flights"] == "4" and r["window_us"] == "100")["mean_trial_us"]) for m in modes]
b = ax[1].bar(names, cost, width=.55, color=C[0])
for rect, v in zip(b, cost):
    ax[1].text(rect.get_x() + rect.get_width() / 2, v + 8, f"{v:.0f} µs", ha="center", fontsize=8)
ax[1].set(ylabel="Durée moyenne d'un essai (µs)", title="Coût temporel (4 vols, fenêtre 100 µs)")
save(fig, "sync/sync_results.png")

# ---------------- M5 scheduling ----------------
tl = rows(EV / "sched_timeline.csv")
summ = rows(EV / "sched_summary.csv")
S["sched"] = {"summary": summ}


def gantt(setname, horizon, fname, title):
    tasks = []
    for r in summ:
        if r["set"] == setname and r["task"] not in tasks:
            tasks.append(r["task"])
    fig, axes = plt.subplots(3, 1, figsize=(10, 1.1 + 0.42 * len(tasks) * 3), sharex=True)
    for ax, pol in zip(axes, ["RM", "DM", "EDF"]):
        for r in tl:
            if r["set"] != setname or r["policy"] != pol:
                continue
            s, e = float(r["start_ms"]), float(r["end_ms"])
            if r["task"].startswith("MISS:"):
                y = tasks.index(r["task"][5:])
                ax.plot([s], [y], marker="x", color=CRIT, markersize=9, markeredgewidth=2, zorder=5)
                ax.annotate("échéance\nmanquée", (s, y), xytext=(4, 10), textcoords="offset points",
                            fontsize=7, color=INK)
            elif r["task"] != "idle" and s < horizon:
                y = tasks.index(r["task"])
                ax.barh(y, min(e, horizon) - s, left=s, height=.56, color=C[y % 6],
                        edgecolor="white", linewidth=1)
        ax.set_yticks(range(len(tasks)), [t.split(" ", 1)[0] + " " + t.split(" ", 1)[1] if " " in t else t for t in tasks], fontsize=8)
        ax.invert_yaxis()
        ax.set_xlim(0, horizon)
        ax.set_xticks(np.arange(0, horizon + 1, 10))
        ax.set_title(pol, loc="left")
        ax.grid(axis="y", visible=False)
    axes[-1].set_xlabel("Temps (ms)")
    fig.suptitle(title, fontsize=10, fontweight="bold")
    save(fig, fname)


gantt("S1", 100, "sched/gantt_s1.png", "Jeu S1 (exemple du sujet) — une hyperpériode (100 ms)")
gantt("S2", 100, "sched/gantt_s2.png", "Jeu S2 (échéance contrainte D < T) — 100 premières ms")
gantt("S3", 100, "sched/gantt_s3.png", "Jeu S3 = S1 + rafale de 3 demandes de porte à t = 40 ms")

load = rows(EV / "sched_load.csv")
fig, axes = plt.subplots(1, 2, figsize=(10, 3.5), sharey=True)
for ax, sn in zip(axes, ["S1", "S2"]):
    ends = {}
    for i, pol in enumerate(["RM", "DM", "EDF"]):
        d = [r for r in load if r["set"] == sn and r["policy"] == pol]
        x = [float(r["U"]) for r in d]; y = [100 * float(r["miss_ratio"]) for r in d]
        ax.plot(x, y, color=C[i], lw=2, marker="osD"[i], ms=4, label=pol)
        ends[pol] = (x[-1], y[-1])
    if abs(ends["RM"][1] - ends["DM"][1]) < 0.5:
        ax.annotate("RM = DM", ends["RM"], xytext=(5, 0), textcoords="offset points", fontsize=8, va="center")
    else:
        hi = "RM" if ends["RM"][1] > ends["DM"][1] else "DM"
        for pol in ("RM", "DM"):
            ax.annotate(pol, ends[pol], xytext=(5, 5 if pol == hi else -5), textcoords="offset points", fontsize=8, va="center")
    ax.annotate("EDF", ends["EDF"], xytext=(5, 0), textcoords="offset points", fontsize=8, va="center")
    ax.axvline(1.0, color=MUTED, lw=1, ls="--")
    ax.text(1.005, 101, "U = 1", fontsize=7, color=MUTED, va="top")
    ax.set(title=f"Jeu {sn} : effet de la charge", xlabel="Utilisation U (WCET multipliés)")
    ax.margins(x=.08)
axes[0].set_ylabel("Travaux en dépassement (%)")
axes[0].legend(loc="upper left")
save(fig, "sched/load_sweep.png")
S["sched"]["load"] = load

rnd = rows(EV / "sched_random.csv")
fig, ax = plt.subplots(figsize=(6.2, 3.4))
for i, (pol, name) in enumerate([("RM", "RM (= DM, échéances implicites)"), ("EDF", "EDF")]):
    d = [r for r in rnd if r["policy"] == pol]
    x = [float(r["U"]) for r in d]; y = [100 * float(r["ratio"]) for r in d]
    ax.plot(x, y, color=C[0 if pol == "RM" else 2], lw=2, marker="oD"[i], ms=4, label=name)
    ax.annotate(f"{y[-1]:.1f} %".replace(".", ","), (x[-1], y[-1]), xytext=(6, 0), textcoords="offset points", fontsize=8, va="center")
ax.axvline(0.7798, color=MUTED, lw=1, ls="--")
ax.text(0.776, 88, "borne de Liu & Layland\n(n = 3) : 0,780", fontsize=7, color=MUTED, ha="right")
ax.set(xlabel="Utilisation U", ylabel="Jeux ordonnançables (%)", ylim=(55, 104),
       title="300 jeux aléatoires de 3 tâches par niveau de charge")
ax.margins(x=.12)
ax.legend(loc="lower left")
save(fig, "sched/random_sets.png")
S["sched"]["random"] = rnd

# ---------------- M6 fixed vs AI ----------------
m6 = {}
for mode in ["alone", "load"]:
    for pol in ["fixed", "ai"]:
        acc = {}
        for d in sorted(glob.glob(str(EV / f"m6/{mode}_{pol}_*"))):
            dec = rows(pathlib.Path(d) / "node_a_decisions.csv")
            for k, r in enumerate(dec):
                if r["flight"] in ("TU701", "TU702", "TU703"):
                    a = acc.setdefault(r["flight"], {"e2e": [], "rank": [], "risk": [], "gate": []})
                    a["e2e"].append(float(r["e2e_ms"])); a["rank"].append(k + 1)
                    a["risk"].append(float(r["risk"])); a["gate"].append(r["gate"] or "-")
            others = [float(r["e2e_ms"]) for r in dec if r["flight"].startswith("TU8")]
            if others:
                acc.setdefault("background", {"e2e": [], "rank": [], "risk": [], "gate": []})["e2e"].append(st.mean(others))
        m6[f"{mode}_{pol}"] = {f: {"mean_ms": st.mean(v["e2e"]), "min_ms": min(v["e2e"]), "max_ms": max(v["e2e"]),
                                   "runs": len(v["e2e"]), "mean_rank": st.mean(v["rank"]) if v["rank"] else None,
                                   "risk": st.mean(v["risk"]) if v["risk"] else None,
                                   "gates": sorted(set(v["gate"]))} for f, v in acc.items()}
S["m6"] = m6
fig, axes = plt.subplots(1, 2, figsize=(10, 3.7))
fl = ["TU701", "TU703", "TU702"]
for ax, mode, title in zip(axes, ["alone", "load"], ["3 retards simultanés", "3 retards derrière 12 demandes de porte"]):
    x = np.arange(3)
    for i, (pol, name) in enumerate([("fixed", "Priorité fixe (FIFO)"), ("ai", "Priorité assistée par IA")]):
        d = m6[f"{mode}_{pol}"]
        y = [d[f]["mean_ms"] for f in fl]
        err = [[d[f]["mean_ms"] - d[f]["min_ms"] for f in fl], [d[f]["max_ms"] - d[f]["mean_ms"] for f in fl]]
        ax.bar(x + (i - .5) * .36, y, width=.32, color=C[i], label=name, yerr=err,
               error_kw={"ecolor": MUTED, "elinewidth": 1, "capsize": 2})
        for xi, yi, e in zip(x, y, err[1]):
            ax.text(xi + (i - .5) * .36, yi + e + max(y) * .03, f"{yi:.0f}", ha="center", fontsize=8)
    ax.set_xticks(x, [f"{f}\nrisque {m6[mode + '_ai'][f]['risk']:.2f}".replace(".", ",") for f in fl])
    ax.set(title=title, ylabel="Événement → décision (ms)")
    ax.margins(y=.12)
    ax.grid(axis="x", visible=False)
h, l = axes[0].get_legend_handles_labels()
fig.legend(h, l, loc="lower center", ncol=2, bbox_to_anchor=(.5, -.01))
fig.tight_layout(rect=(0, .06, 1, 1))
fig.savefig(FIG / "decision/m6_fixed_vs_ai.png")
plt.close(fig)

# ---------------- M8 load ----------------
loadr = {}
for n in [5, 10, 20, 40]:
    e2e, t3m, t3n, maxes, res = [], 0, 0, [], []
    for d in sorted(glob.glob(str(EV / f"load/burst{n}_*"))):
        dec = rows(pathlib.Path(d) / "node_a_decisions.csv")
        v = [float(r["e2e_ms"]) for r in dec]
        e2e += v; maxes.append(max(v))
        res.append((sum(r["status"] == "OK" for r in dec), len(dec)))
        for r in rows(pathlib.Path(d) / "node_c_stats.csv"):
            if r["task"].startswith("T3"):
                t3m += int(r["misses"]); t3n += int(r["count"])
    loadr[n + 3] = {"events": n + 3, "decisions": len(e2e), "mean_ms": st.mean(e2e), "p50_ms": float(np.percentile(e2e, 50)),
                    "p95_ms": float(np.percentile(e2e, 95)), "max_ms": max(e2e), "t3_miss": t3m, "t3_jobs": t3n,
                    "ok": sum(a for a, _ in res), "total": sum(b for _, b in res)}
S["load"] = loadr
fig, ax = plt.subplots(figsize=(6.4, 3.5))
xs = sorted(loadr)
for i, (k, name, dy) in enumerate([("mean_ms", "moyenne", 0), ("p95_ms", "95e centile", -7), ("max_ms", "maximum", 7)]):
    ys = [loadr[x][k] for x in xs]
    ax.plot(xs, ys, color=C[i], lw=2, marker="osD"[i], ms=5, label=name)
    ax.annotate(f"{name} : {ys[-1]:.0f} ms", (xs[-1], ys[-1]), xytext=(7, dy), textcoords="offset points", fontsize=8, va="center")
ax.axhline(200, color=MUTED, lw=1, ls="--")
ax.text(xs[1] + 1, 204, "échéance T3 = 200 ms", fontsize=7, color=MUTED)
ax.set_xticks(xs)
ax.set_xlim(xs[0] - 2, xs[-1] + 15)
ax.set(xlabel="Nombre d'événements envoyés", ylabel="Événement → décision (ms)",
       title="Montée en charge : temps de réponse de bout en bout")
ax.legend(loc="center left", bbox_to_anchor=(0.02, 0.62))
save(fig, "integration/load_latency.png")

# ---------------- scenarios, M3, M7 ----------------
for name in ["scenario_reference", "scenario_professor", "scenario_professor_noai", "scenario_professor_slowai"]:
    S[name] = {"decisions": rows(EV / name / "node_a_decisions.csv"), "node_a": rows(EV / name / "node_a_stats.csv"),
               "node_c": rows(EV / name / "node_c_stats.csv"), "jobs": rows(EV / name / "node_c_jobs.csv")}
S["m3"] = {k: {"node_a": rows(EV / "m3" / k / "node_a_stats.csv"), "node_c": rows(EV / "m3" / k / "node_c_stats.csv")}
           for k in ["alone", "cpu_hogs"]}
net = rows(EV / "m7/net_bench.csv")
S["net"] = net
fig, ax = plt.subplots(figsize=(6.4, 3.5))
for i, (t, name) in enumerate([("NodeA-C", "Nœud A (C)"), ("NodeB-Python", "Nœud B (Python)")]):
    d = [r for r in net if r["target"] == t and r["mode"] == "burst"]
    x = [int(r["n"]) for r in d]; y = [float(r["mean_us"]) / 1000 for r in d]
    ax.plot(x, y, color=C[i], lw=2, marker="os"[i], ms=5, label=name)
    ax.annotate(f"{y[-1]:.1f} ms".replace(".", ","), (x[-1], y[-1]), xytext=(-4, 7), textcoords="offset points", fontsize=8, ha="right")
ax.set(xscale="log", yscale="log", xlabel="Messages envoyés en rafale (échelle log)",
       ylabel="Latence moyenne par message (ms, log)", title="Effet du nombre de messages sur la latence")
ax.legend(loc="upper left")
save(fig, "distributed/net_latency.png")

S["ai"] = json.loads((EV / "ai_metrics.json").read_text())
S["environment"] = (EV / "environment.txt").read_text().splitlines()
(EV / "summary.json").write_text(json.dumps(S, indent=1))
print("figures ->", FIG, "| summary ->", EV / "summary.json")
