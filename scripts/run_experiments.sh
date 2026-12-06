#!/usr/bin/env bash
# Regenerates every measurement used in the report (reports/evidence/).
# Needs: make all, and a Python with ai/requirements.txt (PYTHON=...).
set -euo pipefail
cd "$(dirname "$0")/.."
export PYTHON=${PYTHON:-python3}
EV=reports/evidence
RUN=scripts/run_scenario.sh
mkdir -p $EV
uname -srm > $EV/environment.txt; nproc >> $EV/environment.txt; gcc --version | head -1 >> $EV/environment.txt
"$PYTHON" --version >> $EV/environment.txt

echo "== M4 synchronisation"; build/race_demo 5000 $EV/sync_results.csv | tee $EV/sync_results.log
echo "== M5 scheduling";      build/sched_demo $EV | tee $EV/sched_results.log

echo "== M8 reference + professor scenarios"
$RUN $EV/scenario_reference scenarios/reference.txt
$RUN $EV/scenario_professor scenarios/professor_demo.txt
$RUN $EV/scenario_professor_noai scenarios/professor_demo.txt --no-ai
$RUN $EV/scenario_professor_slowai scenarios/professor_demo.txt --ai-delay-ms 300 --settle 3

echo "== M6 fixed vs AI priority: three simultaneous delays, alone then behind 12 requests"
for pol in fixed ai; do
  for rep in 1 2 3 4 5; do
    $RUN $EV/m6/alone_${pol}_$rep scenarios/m6_three_flights.txt --policy $pol --queue 90 --work-ms 20 --settle 2 > /dev/null
    $RUN $EV/m6/load_${pol}_$rep scenarios/m6_three_flights.txt --policy $pol --queue 90 --burst 12 --work-ms 20 --settle 3 > /dev/null
  done
done

echo "== M8 load: number of events doubled"
for n in 5 10 20 40; do
  for rep in 1 2 3; do
    $RUN $EV/load/burst${n}_$rep scenarios/professor_demo.txt --burst $n --settle 3 > /dev/null
  done
done

echo "== M3 periodic tasks: 20 s, alone then with 3 CPU hogs on the same core"
$RUN $EV/m3/alone scenarios/professor_demo.txt --burst 20 --cpu 0 --settle 20 > /dev/null
HOGS=()
for i in 1 2 3; do taskset -c 0 sh -c 'while :; do :; done' & HOGS+=($!); done
$RUN $EV/m3/cpu_hogs scenarios/professor_demo.txt --burst 20 --cpu 0 --settle 20 > /dev/null || true
kill "${HOGS[@]}"

echo "== M7 network measurements"
$RUN $EV/m7 scenarios/reference.txt --bench --settle 1 > /dev/null
cat $EV/m7/net_bench.log
echo "done"
