CC ?= gcc
CFLAGS ?= -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Wpedantic -Werror -O2
INCLUDES = -Isrc/common -Isrc/events -Isrc/state -Isrc/decision -Isrc/integration -Isrc/simulator
LDLIBS = -lpthread -lm
PYTHON ?= python3
BIN = build

CORE = src/events/event_manager.c src/state/airport_state.c \
       src/integration/decision_adapter.c src/simulator/airport_simulator.c \
       src/decision/decision_engine.c
RT = src/rt/rt_stats.c src/rt/event_queue.c src/resource/resource_manager.c
NET = src/net/net.c

TESTS = $(BIN)/test_airport_state $(BIN)/test_core_integration $(BIN)/test_event_manager \
        $(BIN)/test_decision_engine $(BIN)/test_resource_manager
APPS = $(BIN)/race_demo $(BIN)/sched_demo $(BIN)/node_core $(BIN)/node_decision \
       $(BIN)/event_source $(BIN)/net_bench

.PHONY: all test clean demo apps experiments ai
all: $(TESTS) $(APPS)
apps: $(APPS)

$(BIN):
	mkdir -p $(BIN)

# ---- tests ----
$(BIN)/test_airport_state: tests/test_airport_state.c src/state/airport_state.c src/events/event_manager.c | $(BIN)
	$(CC) $(CFLAGS) $(INCLUDES) $^ -o $@
$(BIN)/test_core_integration: tests/test_core_integration.c $(CORE) | $(BIN)
	$(CC) $(CFLAGS) $(INCLUDES) $^ -lm -o $@
$(BIN)/test_event_manager: tests/test_event_manager.c src/events/event_manager.c | $(BIN)
	$(CC) $(CFLAGS) $(INCLUDES) $^ -o $@
$(BIN)/test_decision_engine: tests/test_decision_engine.c src/decision/decision_engine.c | $(BIN)
	$(CC) $(CFLAGS) $(INCLUDES) $^ -lm -o $@
$(BIN)/test_resource_manager: tests/test_resource_manager.c src/core/scenario.c $(RT) src/state/airport_state.c \
		src/events/event_manager.c src/integration/decision_adapter.c src/sched/sched_sim.c | $(BIN)
	$(CC) $(CFLAGS) $(INCLUDES) $^ $(LDLIBS) -o $@

test: $(TESTS)
	./$(BIN)/test_airport_state
	./$(BIN)/test_core_integration
	./$(BIN)/test_event_manager
	./$(BIN)/test_decision_engine
	./$(BIN)/test_resource_manager

# ---- applications ----
$(BIN)/race_demo: apps/race_demo.c $(RT) src/state/airport_state.c src/events/event_manager.c \
		src/integration/decision_adapter.c | $(BIN)
	$(CC) $(CFLAGS) $(INCLUDES) $^ $(LDLIBS) -o $@
$(BIN)/sched_demo: apps/sched_demo.c src/sched/sched_sim.c | $(BIN)
	$(CC) $(CFLAGS) $^ -lm -o $@
$(BIN)/node_core: apps/node_core.c src/core/scenario.c $(RT) src/state/airport_state.c src/events/event_manager.c \
		src/integration/decision_adapter.c $(NET) | $(BIN)
	$(CC) $(CFLAGS) $(INCLUDES) $^ $(LDLIBS) -o $@
$(BIN)/node_decision: apps/node_decision.c src/decision/decision_engine.c $(NET) src/rt/rt_stats.c | $(BIN)
	$(CC) $(CFLAGS) $(INCLUDES) $^ $(LDLIBS) -o $@
$(BIN)/event_source: apps/event_source.c $(NET) | $(BIN)
	$(CC) $(CFLAGS) $(INCLUDES) $^ -o $@
$(BIN)/net_bench: apps/net_bench.c $(NET) src/rt/rt_stats.c | $(BIN)
	$(CC) $(CFLAGS) $(INCLUDES) $^ $(LDLIBS) -o $@

# ---- AI (needs ai/requirements.txt installed) ----
ai:
	$(PYTHON) ai/generate_dataset.py
	$(PYTHON) ai/train.py

# Professor demonstration (3 nodes) and full experiment campaign
demo: apps
	PYTHON=$(PYTHON) scripts/run_scenario.sh reports/evidence/demo scenarios/professor_demo.txt
	cat reports/evidence/demo/node_a_core.log
experiments: all
	PYTHON=$(PYTHON) scripts/run_experiments.sh

clean:
	rm -rf $(BIN) test_airport_state test_core_integration *.o
