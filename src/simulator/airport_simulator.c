#include "airport_simulator.h"
#include <stdio.h>
#include <string.h>

static void copy_id(char *dst, size_t cap, const char *src)
{
    if (src) (void)snprintf(dst, cap, "%s", src);
}

int airport_simulator_init(AirportSimulator *sim)
{
    if (!sim) return -1;
    memset(sim, 0, sizeof(*sim));
    airport_state_init(&sim->state);
    sim->next_event_number = 1;
    return event_manager_init(&sim->event_manager,
                              airport_state_event_handler,
                              &sim->state) == EVENT_MANAGER_OK ? 0 : -1;
}

int airport_simulator_load_demo_scenario(AirportSimulator *sim)
{
    Gate g;
    Flight f;
    GateCompatibility c;
    int i;
    const char *gates[] = {"G12", "G15", "G18"};
    const char *flights[] = {"TU701", "TU702", "TU703"};
    time_t base = (time_t)1800000000; /* deterministic synthetic epoch */

    if (!sim) return -1;
    for (i = 0; i < 3; ++i) {
        memset(&g, 0, sizeof(g));
        copy_id(g.gate_id, sizeof(g.gate_id), gates[i]);
        g.status = AIRPORT_GATE_AVAILABLE;
        g.capacity = 300;
        if (airport_state_add_gate(&sim->state, &g) != AIRPORT_STATE_OK) return -1;
    }

    for (i = 0; i < 3; ++i) {
        memset(&f, 0, sizeof(f));
        copy_id(f.flight_id, sizeof(f.flight_id), flights[i]);
        f.scheduled_arrival = base + (time_t)(i * 900);
        f.scheduled_departure = f.scheduled_arrival + 3600;
        f.passenger_count = (unsigned int)(180 + i * 20);
        f.is_critical = (i == 0);
        if (airport_state_add_flight(&sim->state, &f) != AIRPORT_STATE_OK) return -1;
    }

    for (i = 0; i < 9; ++i) {
        memset(&c, 0, sizeof(c));
        copy_id(c.flight_id, sizeof(c.flight_id), flights[i / 3]);
        copy_id(c.gate_id, sizeof(c.gate_id), gates[i % 3]);
        c.is_compatible = 1;
        if (airport_state_add_compatibility(&sim->state, &c) != AIRPORT_STATE_OK) return -1;
    }
    return 0;
}

int airport_simulator_emit(AirportSimulator *sim,
                           AirportEventType type,
                           const char *flight_id,
                           const char *gate_id,
                           int delay_minutes,
                           time_t timestamp)
{
    AirportEvent e;
    if (!sim || timestamp <= 0) return -1;
    memset(&e, 0, sizeof(e));
    (void)snprintf(e.event_id, sizeof(e.event_id), "EVT-%06u",
                   sim->next_event_number++);
    copy_id(e.source, sizeof(e.source), "airport-simulator");
    e.type = type;
    e.timestamp = timestamp;
    copy_id(e.flight_id, sizeof(e.flight_id), flight_id);
    copy_id(e.gate_id, sizeof(e.gate_id), gate_id);
    e.delay_minutes = delay_minutes;
    return event_manager_publish(&sim->event_manager, &e) == EVENT_MANAGER_OK ? 0 : -1;
}

int airport_simulator_run_gate_failure(AirportSimulator *sim)
{
    AirportFlightState f;
    time_t t = (time_t)1800000000;
    if (!sim) return -1;
    if (airport_state_get_flight(&sim->state, "TU701", &f) != AIRPORT_STATE_OK)
        return -1;
    if (airport_simulator_emit(sim, EVENT_FLIGHT_DELAYED,
                               "TU701", NULL, 20, t + 300) != 0)
        return -1;
    if (airport_simulator_emit(sim, EVENT_GATE_UNAVAILABLE,
                               NULL, "G12", 0, t + 600) != 0)
        return -1;
    return 0;
}
