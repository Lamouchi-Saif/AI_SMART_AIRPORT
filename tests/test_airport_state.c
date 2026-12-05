#include "../src/state/airport_state.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void make_flight(Flight *f, const char *id)
{
    memset(f, 0, sizeof(*f));
    snprintf(f->flight_id, sizeof(f->flight_id), "%s", id);
    f->scheduled_arrival = 1000;
    f->scheduled_departure = 5000;
}

static void make_gate(Gate *g, const char *id)
{
    memset(g, 0, sizeof(*g));
    snprintf(g->gate_id, sizeof(g->gate_id), "%s", id);
    g->status = AIRPORT_GATE_AVAILABLE;
    g->capacity = 250;
}

int main(void)
{
    AirportState s;
    Flight f1, f2;
    Gate g;
    GateCompatibility c;
    Occupancy o1, o2;
    AirportEvent e;
    AirportFlightState got;
    AirportGateState got_gate;

    airport_state_init(&s);
    make_flight(&f1, "TU701");
    make_flight(&f2, "TU702");
    make_gate(&g, "G12");
    assert(airport_state_add_flight(&s, &f1) == AIRPORT_STATE_OK);
    assert(airport_state_add_flight(&s, &f2) == AIRPORT_STATE_OK);
    assert(airport_state_add_gate(&s, &g) == AIRPORT_STATE_OK);

    memset(&c, 0, sizeof(c));
    strcpy(c.flight_id, "TU701"); strcpy(c.gate_id, "G12"); c.is_compatible = 1;
    assert(airport_state_add_compatibility(&s, &c) == AIRPORT_STATE_OK);
    strcpy(c.flight_id, "TU702");
    assert(airport_state_add_compatibility(&s, &c) == AIRPORT_STATE_OK);

    memset(&o1, 0, sizeof(o1));
    strcpy(o1.flight_id, "TU701"); strcpy(o1.gate_id, "G12");
    o1.start_time = 1100; o1.end_time = 2000;
    assert(airport_state_add_occupancy(&s, &o1) == AIRPORT_STATE_OK);

    o2 = o1; strcpy(o2.flight_id, "TU702");
    o2.start_time = 1500; o2.end_time = 2500;
    assert(airport_state_add_occupancy(&s, &o2) == AIRPORT_STATE_CONFLICT);

    memset(&e, 0, sizeof(e));
    strcpy(e.event_id, "EVT-1"); strcpy(e.source, "test");
    strcpy(e.flight_id, "TU701"); e.type = EVENT_FLIGHT_DELAYED;
    e.timestamp = 1200; e.delay_minutes = 15;
    assert(airport_state_apply_event(&s, &e) == AIRPORT_STATE_OK);
    assert(airport_state_get_flight(&s, "TU701", &got) == AIRPORT_STATE_OK);
    assert(got.estimated_arrival == 1900);

    memset(&e, 0, sizeof(e));
    strcpy(e.event_id, "EVT-2"); strcpy(e.source, "test");
    strcpy(e.gate_id, "G12"); e.type = EVENT_GATE_UNAVAILABLE; e.timestamp = 1300;
    assert(airport_state_apply_event(&s, &e) == AIRPORT_STATE_OK);
    assert(airport_state_get_gate(&s, "G12", &got_gate) == AIRPORT_STATE_OK);
    assert(got_gate.gate.status == AIRPORT_GATE_UNAVAILABLE);

    assert(airport_state_release_occupancy(&s, "TU701", "G12") == AIRPORT_STATE_OK);
    puts("airport_state: all tests passed");
    return 0;
}
