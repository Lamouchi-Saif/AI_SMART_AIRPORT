#include "decision_adapter.h"
#include <stdio.h>
#include <string.h>

static int remaining_minutes(time_t end, time_t now)
{
    time_t seconds = end - now;
    if (seconds <= 0) return 0;
    return (int)((seconds + 59) / 60);
}

int airport_state_build_decision_inputs(
    const AirportState *s,
    const char *flight_id,
    int deadline_minutes,
    time_t now,
    FlightRequest *fr,
    GateData gates_out[],
    int cap,
    int *count)
{
    AirportFlightState fs;
    size_t i;
    if (!s || !flight_id || !fr || !gates_out || !count ||
        cap < 0 || deadline_minutes < 0 || now <= 0)
        return -1;
    if (airport_state_get_flight(s, flight_id, &fs) != AIRPORT_STATE_OK)
        return -1;

    memset(fr, 0, sizeof(*fr));
    (void)snprintf(fr->flight_id, sizeof(fr->flight_id), "%s", fs.flight.flight_id);
    (void)snprintf(fr->current_gate_id, sizeof(fr->current_gate_id), "%s",
                   fs.flight.current_gate_id);
    fr->deadline_minutes = deadline_minutes;
    fr->is_critical = fs.flight.is_critical;

    *count = 0;
    for (i = 0; i < s->gate_count; ++i) {
        const AirportGateState *gs = &s->gates[i];
        GateData *gd;
        int estimate = 0;
        size_t j;
        if (*count >= cap) return -1;
        gd = &gates_out[*count];
        memset(gd, 0, sizeof(*gd));
        (void)snprintf(gd->gate_id, sizeof(gd->gate_id), "%s", gs->gate.gate_id);
        gd->status = (gs->gate.status == AIRPORT_GATE_AVAILABLE)
            ? GATE_AVAILABLE : GATE_UNAVAILABLE;
        gd->is_compatible = airport_state_is_compatible(s, flight_id, gs->gate.gate_id);

        for (j = 0; j < s->occupancy_count; ++j) {
            const Occupancy *o = &s->occupancies[j];
            if (strcmp(o->gate_id, gs->gate.gate_id) == 0 &&
                o->end_time > now) {
                int r = remaining_minutes(o->end_time, now);
                if (r > estimate) estimate = r;
            }
        }
        gd->estimated_occupancy_minutes = estimate;
        ++(*count);
    }
    return 0;
}
