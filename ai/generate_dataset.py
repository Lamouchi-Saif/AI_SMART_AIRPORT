"""Synthetic but coherent dataset generator for the Smart Gate AI models.

Two targets are produced from the same simulated turnarounds:
  * occupancy_min  : real gate occupancy duration (regression, Node B model 1)
  * missed_connection : 1 if the connecting group misses its next flight
                        (classification, used by the intelligent scheduler)

The generative rules are deliberately simple and documented so that the
report can explain them. The seed makes the data reproducible.
"""
import argparse
import numpy as np
import pandas as pd

FEATURES_OCC = ["aircraft_wide", "passengers", "arrival_delay_min", "hour",
                "is_international", "security_queue", "ground_crews", "weather"]
FEATURES_RISK = ["arrival_delay_min", "connection_window_min", "gate_distance_m",
                 "security_queue", "connecting_passengers"]


DEPLANE_MIN = 8.0             # time to leave the aircraft
WALK_M_PER_MIN = 60.0         # walking speed with luggage
SECURITY_PAX_PER_MIN = 8.0    # security checkpoint throughput
GATE_CLOSE_MIN = 10.0         # gate closes 10 min before departure


def scheduled_turnaround(aircraft_wide):
    """Planned turnaround used by the deterministic (fixed) estimation."""
    return np.where(aircraft_wide == 1, 75.0, 45.0)


def generate(n, seed):
    rng = np.random.default_rng(seed)
    wide = (rng.random(n) < 0.3).astype(int)
    pax = np.where(wide == 1, rng.integers(220, 321, n), rng.integers(110, 191, n))
    delay = np.clip(rng.exponential(12.0, n), 0, 120).round()
    hour = rng.integers(5, 24, n)
    intl = (rng.random(n) < 0.6).astype(int)
    queue = rng.integers(0, 201, n)
    crews = rng.integers(1, 6, n)
    weather = rng.beta(2, 5, n).round(3)          # 0 = clear, 1 = storm
    peak = ((hour >= 7) & (hour <= 9)) | ((hour >= 17) & (hour <= 20))

    occ = (scheduled_turnaround(wide)
           + 0.06 * (pax - np.where(wide == 1, 270, 150))
           + 6.0 * intl + 7.0 * peak
           + 0.04 * queue + 14.0 * weather ** 1.5
           + 4.0 * np.maximum(0, 3 - crews)
           - 0.12 * np.minimum(delay, 60)          # crews speed up delayed turnarounds
           + rng.normal(0, 3.5, n))
    occ = np.clip(occ, 30, 150).round(1)

    # Connection model. window = scheduled time between arrival and the next
    # departure; the delay eats into it, then passengers must leave the aircraft,
    # walk, pass security, and reach the gate before it closes.
    window = rng.integers(25, 121, n)
    dist = rng.integers(100, 1201, n)               # metres between gates
    conn = rng.integers(0, 61, n)
    margin = (window - delay
              - DEPLANE_MIN
              - dist / WALK_M_PER_MIN
              - queue / SECURITY_PAX_PER_MIN
              - 0.05 * conn                         # larger groups are slower
              - GATE_CLOSE_MIN)
    missed = (margin + rng.normal(0, 6.0, n) < 0).astype(int)

    return pd.DataFrame({
        "aircraft_wide": wide, "passengers": pax, "arrival_delay_min": delay,
        "hour": hour, "is_international": intl, "security_queue": queue,
        "ground_crews": crews, "weather": weather,
        "connection_window_min": window, "gate_distance_m": dist,
        "connecting_passengers": conn,
        "occupancy_min": occ, "missed_connection": missed,
    })


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--rows", type=int, default=8000)
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--out", default="ai/data/gate_operations.csv")
    a = ap.parse_args()
    df = generate(a.rows, a.seed)
    df.to_csv(a.out, index=False)
    print(f"{len(df)} rows -> {a.out}; missed_connection rate = {df.missed_connection.mean():.3f}; "
          f"occupancy mean = {df.occupancy_min.mean():.1f} min")
