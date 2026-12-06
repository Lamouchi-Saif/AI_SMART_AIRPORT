#!/usr/bin/env bash
# Runs the three nodes (B: AI service, C: decision, A: airport core), replays a
# scenario with the event source, stops the nodes and keeps logs + CSV files.
#
# usage: scripts/run_scenario.sh OUT_DIR SCENARIO_FILE [options]
#   --policy fixed|ai   T4 ordering in Node C            (default ai)
#   --burst N           N load requests sent before the scenario (default 0)
#   --work-ms N         extra T4 work per decision in ms   (default 0)
#   --ai-delay-ms N     fault injection in Node B         (default 0)
#   --no-ai             do not start Node B (fallback test)
#   --settle S          seconds to wait after the scenario (default 2)
#   --cpu N             pin every node on CPU N (taskset) for interference tests
#   --bench             run the network benchmark while the nodes are up
#   --queue N           initial security queue length     (default 40)
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=$1; SCN=$2; shift 2
POLICY=ai; BURST=0; WORK=0; AIDELAY=0; NOAI=0; SETTLE=2; PIN=""; BENCH=0; QUEUE=40
while [ $# -gt 0 ]; do
  case $1 in
    --policy) POLICY=$2; shift 2;; --burst) BURST=$2; shift 2;;
    --work-ms) WORK=$2; shift 2;; --ai-delay-ms) AIDELAY=$2; shift 2;;
    --no-ai) NOAI=1; shift;; --settle) SETTLE=$2; shift 2;;
    --cpu) PIN="taskset -c $2"; shift 2;; --bench) BENCH=1; shift;;
    --queue) QUEUE=$2; shift 2;;
    *) echo "unknown option $1"; exit 2;;
  esac
done
PY=${PYTHON:-python3}
BIN=${BIN:-build}
mkdir -p "$OUT"

wait_port() { for _ in $(seq 1 100); do (exec 3<>/dev/tcp/127.0.0.1/$1) 2>/dev/null && return 0; sleep 0.1; done; echo "port $1 not ready"; return 1; }

A=""; B=""; C=""
cleanup() { for p in $A $C $B; do kill -TERM "$p" 2>/dev/null || true; done; }
trap cleanup EXIT
if [ "$NOAI" = 0 ]; then
  $PIN "$PY" ai/ai_service.py --quiet --port 5002 --delay-ms "$AIDELAY" > "$OUT/node_b_ai.log" 2>&1 & B=$!
  wait_port 5002
fi
$PIN "$BIN/node_decision" --policy "$POLICY" --work-ms "$WORK" --stats "$OUT/node_c_stats.csv" \
    --jobs "$OUT/node_c_jobs.csv" > "$OUT/node_c_decision.log" 2>&1 & C=$!
sleep 0.2
$PIN "$BIN/node_core" --queue "$QUEUE" --stats "$OUT/node_a_stats.csv" --csv "$OUT/node_a_decisions.csv" > "$OUT/node_a_core.log" 2>&1 & A=$!
wait_port 5001
"$BIN/event_source" --burst "$BURST" "$SCN"
sleep "$SETTLE"
if [ "$BENCH" = 1 ]; then "$BIN/net_bench" "$OUT/net_bench.csv" > "$OUT/net_bench.log"; fi
kill -TERM $A 2>/dev/null || true; wait $A 2>/dev/null || true
kill -TERM $C 2>/dev/null || true; wait $C 2>/dev/null || true   # C also stops when A closes the link
if [ -n "$B" ]; then kill -TERM $B 2>/dev/null || true; wait $B 2>/dev/null || true; fi
trap - EXIT
echo "results in $OUT"
