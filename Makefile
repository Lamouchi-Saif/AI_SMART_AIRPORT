CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
INCLUDES = -Isrc/common -Isrc/events -Isrc/state -Isrc/decision -Isrc/integration -Isrc/simulator

CORE = src/events/event_manager.c src/state/airport_state.c \
       src/integration/decision_adapter.c src/simulator/airport_simulator.c \
       src/decision/decision_engine.c

.PHONY: all test clean demo
all: test_core_integration test_airport_state

test_airport_state: tests/test_airport_state.c src/state/airport_state.c src/events/event_manager.c
	$(CC) $(CFLAGS) $(INCLUDES) $^ -o $@

test_core_integration: tests/test_core_integration.c $(CORE)
	$(CC) $(CFLAGS) $(INCLUDES) $^ -lm -o $@

test: all
	./test_airport_state
	./test_core_integration

demo: test_core_integration
	./test_core_integration

clean:
	rm -f test_airport_state test_core_integration *.o
