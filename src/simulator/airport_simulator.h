#ifndef AIRPORT_SIMULATOR_H
#define AIRPORT_SIMULATOR_H

#include "../events/event_manager.h"
#include "../state/airport_state.h"

typedef struct {
    EventManager event_manager;
    AirportState state;
    unsigned int next_event_number;
} AirportSimulator;

int airport_simulator_init(AirportSimulator *sim);
int airport_simulator_load_demo_scenario(AirportSimulator *sim);
int airport_simulator_emit(AirportSimulator *sim,
                           AirportEventType type,
                           const char *flight_id,
                           const char *gate_id,
                           int delay_minutes,
                           time_t timestamp);
int airport_simulator_run_gate_failure(AirportSimulator *sim);

#endif
