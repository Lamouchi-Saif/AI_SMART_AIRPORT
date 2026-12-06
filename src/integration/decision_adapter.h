#ifndef DECISION_ADAPTER_H
#define DECISION_ADAPTER_H

#include "../state/airport_state.h"
#include "../decision/decision_engine.h"

/*
 * deadline_minutes is supplied by the caller/task policy. It is NOT inferred
 * from scheduled arrival/departure because those timestamps do not define
 * the operational deadline by themselves.
 *
 * occupancy estimate is the remaining scheduled occupancy duration from
 * now, rounded up to minutes. Occupancy intervals are supplied by the state.
 */
int airport_state_build_decision_inputs(
    const AirportState *state,
    const char *flight_id,
    int deadline_minutes,
    time_t now,
    FlightRequest *flight_request,
    GateData gates_out[],
    int gates_capacity,
    int *gate_count
);

#endif
