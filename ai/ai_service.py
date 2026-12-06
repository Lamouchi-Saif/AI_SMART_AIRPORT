"""Node B - AI Service (Python).

TCP server, one JSON object per line. Every message carries the common
envelope {id, type, origin, ts_us} required by the distributed architecture.

Requests handled:
  PING     -> PONG (latency measurements)
  PREDICT  -> PREDICTION
     fields : flight, hour, is_international, security_queue, ground_crews, weather,
              gates  = "G15:wide:pax:delay:elapsed:intl:arrival_hour;G18:..." (current occupant of
                       each candidate gate, or "G18:-" when the gate is empty)
              optional risk fields: arrival_delay_min, connection_window_min,
              gate_distance_m, connecting_passengers
     reply  : predictions = "G15:remaining_min:confidence;..." (-1 when the gate has
              no current occupant: the caller keeps its own estimate), risk, inference_ms

The service never reserves anything: it only returns estimates. The caller
(Node C) applies its own time budget and falls back to fixed estimates.
"""
import argparse, json, pathlib, socketserver, sys, threading, time
import joblib
import numpy as np
import pandas as pd

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from generate_dataset import FEATURES_OCC, FEATURES_RISK  # noqa: E402

MOD = pathlib.Path(__file__).resolve().parent / "models"
OCC = joblib.load(MOD / "occupancy_rf.joblib")
RISK = joblib.load(MOD / "connection_risk_lr.joblib")
COUNTER = iter(range(1, 1 << 62)); LOCK = threading.Lock()
ARGS = None


def now_us():
    return time.time_ns() // 1000


def envelope(mtype, reply_to, **fields):
    with LOCK:
        n = next(COUNTER)
    return {"id": f"B-{n:06d}", "type": mtype, "origin": "ai-service", "ts_us": now_us(),
            "reply_to": reply_to, **fields}


def predict(req):
    t0 = time.perf_counter()
    rows, empty, order = [], {}, []
    for item in filter(None, req.get("gates", "").split(";")):
        parts = item.split(":")
        order.append(parts[0])
        if len(parts) < 5 or parts[1] == "-":
            empty[parts[0]] = True
            continue
        wide, pax, delay, elapsed = int(parts[1]), int(parts[2]), float(parts[3]), float(parts[4])
        intl = int(parts[5]) if len(parts) > 5 else req.get("is_international", 1)
        hour = int(parts[6]) if len(parts) > 6 else req.get("hour", 10)
        rows.append((parts[0], elapsed, [wide, pax, delay, hour, intl,
                                         req.get("security_queue", 0), req.get("ground_crews", 3),
                                         req.get("weather", 0.2)]))
    preds = []
    if rows:
        X = pd.DataFrame([r[2] for r in rows], columns=FEATURES_OCC)
        per_tree = np.stack([t.predict(X.values) for t in OCC.estimators_])
        mean, std = per_tree.mean(0), per_tree.std(0)
        conf = np.clip(1 - std / np.maximum(mean, 1) * 4, 0, 1)
        res = {r[0]: (max(0, int(round(m - r[1]))), float(c)) for r, m, c in zip(rows, mean, conf)}
    else:
        res = {}
    for g in order:
        rem, c = (-1, 0.0) if g in empty else res[g]   # -1 = no occupant, no prediction
        preds.append(f"{g}:{rem}:{c:.3f}")
    risk = -1.0
    if all(k in req for k in FEATURES_RISK):
        risk = float(RISK.predict_proba(pd.DataFrame([[req[k] for k in FEATURES_RISK]], columns=FEATURES_RISK))[0, 1])
    if ARGS.delay_ms > 0:                       # fault injection: slow AI node
        time.sleep(ARGS.delay_ms / 1000)
    return ";".join(preds), risk, (time.perf_counter() - t0) * 1e3


class Handler(socketserver.StreamRequestHandler):
    def handle(self):
        for line in self.rfile:
            try:
                req = json.loads(line)
            except json.JSONDecodeError:
                continue
            if req.get("type") == "PING":
                rep = envelope("PONG", req.get("id"))
            elif req.get("type") == "PREDICT":
                p, risk, ms = predict(req)
                rep = envelope("PREDICTION", req.get("id"), flight=req.get("flight", ""),
                               predictions=p, risk=round(risk, 4), inference_ms=round(ms, 3))
                if not ARGS.quiet:
                    print(f"[ai-service] {req.get('flight')} -> {p} risk={risk:.3f} ({ms:.2f} ms)", flush=True)
            else:
                rep = envelope("ERROR", req.get("id"), reason="unknown type")
            self.wfile.write((json.dumps(rep, separators=(",", ":")) + "\n").encode())


class Server(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=5002)
    ap.add_argument("--delay-ms", type=float, default=0.0, help="inject artificial inference delay")
    ap.add_argument("--quiet", action="store_true")
    ARGS = ap.parse_args()
    # Warm-up: the first prediction pays one-off costs (lazy imports, caches).
    _d, ARGS.delay_ms = ARGS.delay_ms, 0.0
    for _ in range(5):
        predict({"gates": "G15:1:250:0:30:1:9;G18:0:150:0:10:0:9", "arrival_delay_min": 10,
                 "connection_window_min": 60, "gate_distance_m": 400, "security_queue": 50,
                 "connecting_passengers": 20})
    ARGS.delay_ms = _d
    with Server(("127.0.0.1", ARGS.port), Handler) as s:
        print(f"[ai-service] listening on 127.0.0.1:{ARGS.port} (delay {ARGS.delay_ms} ms)", flush=True)
        s.serve_forever()
