# Real-time, AI and distributed integration (M2 – M8)

This document describes the modules added on top of the Event Manager / State
Manager (Member 1) and the Decision Engine (Member 6), and how to reproduce
every measurement used in the report.

## Layout

| Path | Content |
| --- | --- |
| `ai/` | Dataset generator, training script, saved models, **Node B** (`ai_service.py`) |
| `src/rt/` | `CLOCK_MONOTONIC` helpers, response-time statistics, monitor-based event queue |
| `src/resource/` | **Resource Manager**: mutex + condition-variable monitor around `AirportState`, counting semaphore for buses |
| `src/sched/` | Preemptive RM / DM / EDF simulator and response-time analysis |
| `src/net/` | TCP + JSON-lines transport (`id`, `type`, `origin`, `ts_us` envelope) |
| `src/core/` | Scenario data (gates, flights, compatibilities, occupancies) |
| `apps/node_core.c` | **Node A** – Airport Core: threads T0 (events), T1 (100 ms), T2 (500 ms), reservation |
| `apps/node_decision.c` | **Node C** – Decision & Scheduling: threads T3 (AI, budget + fallback), T4 (decision) |
| `apps/event_source.c` | Replays `scenarios/*.txt`, optional burst of requests |
| `apps/race_demo.c` | M4 experiment: unsafe vs mutex vs semaphores vs monitor, bus pool |
| `apps/sched_demo.c` | M5 study: task sets S1–S3, load sweep, random sets |
| `apps/net_bench.c` | M7 latency measurements |
| `scripts/` | `run_scenario.sh`, `run_experiments.sh`, `analyze.py` |

## Build and test

```sh
make all          # binaries in build/
make test         # 5 test programs
```

## AI models

```sh
python -m venv .venv && .venv/bin/pip install -r ai/requirements.txt
make ai PYTHON=.venv/bin/python      # regenerates data, models, metrics, figures
```

## Demonstration (3 nodes on localhost)

```sh
make demo PYTHON=.venv/bin/python
# or any scenario / option:
PYTHON=.venv/bin/python scripts/run_scenario.sh out scenarios/professor_demo.txt --policy ai
PYTHON=.venv/bin/python scripts/run_scenario.sh out scenarios/professor_demo.txt --no-ai        # fallback
PYTHON=.venv/bin/python scripts/run_scenario.sh out scenarios/professor_demo.txt --burst 40     # load
```

Ports: Node A 5001, Node B 5002, Node C 5003.

Scenario file format: `offset_ms EVENT HH:MM flight gate delay queue` (`-` = unused).

## Full measurement campaign

```sh
make experiments PYTHON=.venv/bin/python     # about 4 minutes, writes reports/evidence/
.venv/bin/python scripts/analyze.py          # reports/evidence/summary.json + reports/figures/
```

## Notes

- `SCHED_FIFO` is requested for T1/T2 and silently falls back to `SCHED_OTHER`
  without `CAP_SYS_NICE`; the published measurements were taken with `SCHED_OTHER`.
- Node C never writes the gate state: it sends an ordered list of candidate
  gates and Node A re-validates status, compatibility and interval overlap
  inside the Resource Manager critical section.
- If Node B does not answer within the budget (150 ms) Node C uses the fixed
  estimation of the Decision Engine.
