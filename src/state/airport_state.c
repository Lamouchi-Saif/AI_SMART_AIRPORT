#include "airport_state.h"
#include "../events/event_manager.h"
#include <stdio.h>
#include <string.h>

static int bounded_nonempty(const char *s, size_t n)
{
    const char *p;
    if (!s || n == 0) return 0;
    p = (const char *)memchr(s, '\0', n);
    return p != NULL && p != s;
}

static int valid_id(const char *s, size_t n) { return bounded_nonempty(s, n); }

static int find_flight(const AirportState *s, const char *id)
{
    size_t i;
    if (!s || !id) return -1;
    for (i = 0; i < s->flight_count; ++i)
        if (strcmp(s->flights[i].flight.flight_id, id) == 0) return (int)i;
    return -1;
}

static int find_gate(const AirportState *s, const char *id)
{
    size_t i;
    if (!s || !id) return -1;
    for (i = 0; i < s->gate_count; ++i)
        if (strcmp(s->gates[i].gate.gate_id, id) == 0) return (int)i;
    return -1;
}

void airport_state_init(AirportState *s)
{
    if (s) memset(s, 0, sizeof(*s));
}

AirportStateStatus airport_state_add_flight(AirportState *s, const Flight *f)
{
    AirportFlightState *slot;
    if (!s || !f || !valid_id(f->flight_id, AIRPORT_FLIGHT_ID_SIZE))
        return AIRPORT_STATE_INVALID_ARGUMENT;
    if (find_flight(s, f->flight_id) >= 0) return AIRPORT_STATE_ALREADY_EXISTS;
    if (s->flight_count >= AIRPORT_MAX_FLIGHTS) return AIRPORT_STATE_CAPACITY_REACHED;
    if (f->scheduled_departure < f->scheduled_arrival || f->is_critical < 0 || f->is_critical > 1)
        return AIRPORT_STATE_INVALID_DATA;
    slot = &s->flights[s->flight_count++];
    memset(slot, 0, sizeof(*slot));
    slot->flight = *f;
    slot->estimated_arrival = f->scheduled_arrival;
    slot->active = 1;
    return AIRPORT_STATE_OK;
}

AirportStateStatus airport_state_get_flight(const AirportState *s,
                                            const char *id,
                                            AirportFlightState *out)
{
    int i;
    if (!s || !id || !out) return AIRPORT_STATE_INVALID_ARGUMENT;
    i = find_flight(s, id);
    if (i < 0) return AIRPORT_STATE_NOT_FOUND;
    *out = s->flights[i];
    return AIRPORT_STATE_OK;
}

AirportStateStatus airport_state_set_estimated_arrival(AirportState *s,
                                                       const char *id,
                                                       time_t t)
{
    int i;
    if (!s || !id || t <= 0) return AIRPORT_STATE_INVALID_ARGUMENT;
    i = find_flight(s, id);
    if (i < 0) return AIRPORT_STATE_NOT_FOUND;
    s->flights[i].estimated_arrival = t;
    return AIRPORT_STATE_OK;
}

AirportStateStatus airport_state_set_flight_active(AirportState *s,
                                                   const char *id,
                                                   int active)
{
    int i;
    if (!s || !id || (active != 0 && active != 1)) return AIRPORT_STATE_INVALID_ARGUMENT;
    i = find_flight(s, id);
    if (i < 0) return AIRPORT_STATE_NOT_FOUND;
    s->flights[i].active = active;
    return AIRPORT_STATE_OK;
}

AirportStateStatus airport_state_add_gate(AirportState *s, const Gate *g)
{
    AirportGateState *slot;
    if (!s || !g || !valid_id(g->gate_id, AIRPORT_GATE_ID_SIZE))
        return AIRPORT_STATE_INVALID_ARGUMENT;
    if (g->status != AIRPORT_GATE_AVAILABLE && g->status != AIRPORT_GATE_UNAVAILABLE)
        return AIRPORT_STATE_INVALID_DATA;
    if (find_gate(s, g->gate_id) >= 0) return AIRPORT_STATE_ALREADY_EXISTS;
    if (s->gate_count >= AIRPORT_MAX_GATES) return AIRPORT_STATE_CAPACITY_REACHED;
    slot = &s->gates[s->gate_count++];
    memset(slot, 0, sizeof(*slot));
    slot->gate = *g;
    return AIRPORT_STATE_OK;
}

AirportStateStatus airport_state_get_gate(const AirportState *s,
                                          const char *id,
                                          AirportGateState *out)
{
    int i;
    if (!s || !id || !out) return AIRPORT_STATE_INVALID_ARGUMENT;
    i = find_gate(s, id);
    if (i < 0) return AIRPORT_STATE_NOT_FOUND;
    *out = s->gates[i];
    return AIRPORT_STATE_OK;
}

AirportStateStatus airport_state_set_gate_status(AirportState *s,
                                                 const char *id,
                                                 AirportGateStatus status)
{
    int i;
    if (!s || !id) return AIRPORT_STATE_INVALID_ARGUMENT;
    if (status != AIRPORT_GATE_AVAILABLE && status != AIRPORT_GATE_UNAVAILABLE)
        return AIRPORT_STATE_INVALID_DATA;
    i = find_gate(s, id);
    if (i < 0) return AIRPORT_STATE_NOT_FOUND;
    s->gates[i].gate.status = status;
    return AIRPORT_STATE_OK;
}

AirportStateStatus airport_state_add_compatibility(AirportState *s,
                                                    const GateCompatibility *c)
{
    size_t i;
    if (!s || !c || !valid_id(c->flight_id, AIRPORT_FLIGHT_ID_SIZE) ||
        !valid_id(c->gate_id, AIRPORT_GATE_ID_SIZE) ||
        (c->is_compatible != 0 && c->is_compatible != 1))
        return AIRPORT_STATE_INVALID_ARGUMENT;
    if (find_flight(s, c->flight_id) < 0 || find_gate(s, c->gate_id) < 0)
        return AIRPORT_STATE_NOT_FOUND;
    for (i = 0; i < s->compatibility_count; ++i) {
        GateCompatibility *old = &s->compatibilities[i];
        if (strcmp(old->flight_id, c->flight_id) == 0 &&
            strcmp(old->gate_id, c->gate_id) == 0) {
            *old = *c;
            return AIRPORT_STATE_OK;
        }
    }
    if (s->compatibility_count >= AIRPORT_MAX_COMPATIBILITIES)
        return AIRPORT_STATE_CAPACITY_REACHED;
    s->compatibilities[s->compatibility_count++] = *c;
    return AIRPORT_STATE_OK;
}

int airport_state_is_compatible(const AirportState *s,
                                const char *flight_id,
                                const char *gate_id)
{
    size_t i;
    if (!s || !flight_id || !gate_id) return 0;
    for (i = 0; i < s->compatibility_count; ++i)
        if (strcmp(s->compatibilities[i].flight_id, flight_id) == 0 &&
            strcmp(s->compatibilities[i].gate_id, gate_id) == 0)
            return s->compatibilities[i].is_compatible;
    return 0;
}

AirportStateStatus airport_state_add_occupancy(AirportState *s, const Occupancy *o)
{
    int fi, gi;
    size_t i;
    if (!s || !o || !valid_id(o->flight_id, AIRPORT_FLIGHT_ID_SIZE) ||
        !valid_id(o->gate_id, AIRPORT_GATE_ID_SIZE) ||
        o->start_time <= 0 || o->end_time <= o->start_time)
        return AIRPORT_STATE_INVALID_ARGUMENT;
    fi = find_flight(s, o->flight_id);
    gi = find_gate(s, o->gate_id);
    if (fi < 0 || gi < 0) return AIRPORT_STATE_NOT_FOUND;
    if (!airport_state_is_compatible(s, o->flight_id, o->gate_id))
        return AIRPORT_STATE_INVALID_DATA;
    for (i = 0; i < s->occupancy_count; ++i) {
        const Occupancy *x = &s->occupancies[i];
        if (strcmp(x->gate_id, o->gate_id) == 0 &&
            o->start_time < x->end_time && x->start_time < o->end_time)
            return AIRPORT_STATE_CONFLICT;
    }
    if (s->occupancy_count >= AIRPORT_MAX_OCCUPANCIES)
        return AIRPORT_STATE_CAPACITY_REACHED;
    s->occupancies[s->occupancy_count++] = *o;
    (void)snprintf(s->gates[gi].assigned_flight_id,
                   sizeof(s->gates[gi].assigned_flight_id), "%s", o->flight_id);
    (void)snprintf(s->flights[fi].flight.current_gate_id,
                   sizeof(s->flights[fi].flight.current_gate_id), "%s", o->gate_id);
    return AIRPORT_STATE_OK;
}

AirportStateStatus airport_state_release_occupancy(AirportState *s,
                                                   const char *flight_id,
                                                   const char *gate_id)
{
    size_t i;
    int gi;
    if (!s || !flight_id || !gate_id) return AIRPORT_STATE_INVALID_ARGUMENT;
    gi = find_gate(s, gate_id);
    if (gi < 0) return AIRPORT_STATE_NOT_FOUND;
    for (i = 0; i < s->occupancy_count; ++i) {
        Occupancy *o = &s->occupancies[i];
        if (strcmp(o->flight_id, flight_id) == 0 && strcmp(o->gate_id, gate_id) == 0) {
            s->occupancies[i] = s->occupancies[s->occupancy_count - 1];
            --s->occupancy_count;
            if (strcmp(s->gates[gi].assigned_flight_id, flight_id) == 0)
                s->gates[gi].assigned_flight_id[0] = '\0';
            {
                int fi = find_flight(s, flight_id);
                if (fi >= 0 && strcmp(s->flights[fi].flight.current_gate_id, gate_id) == 0)
                    s->flights[fi].flight.current_gate_id[0] = '\0';
            }
            return AIRPORT_STATE_OK;
        }
    }
    return AIRPORT_STATE_NOT_FOUND;
}

int airport_state_gate_is_occupied(const AirportState *s,
                                   const char *gate_id,
                                   time_t at)
{
    size_t i;
    if (!s || !gate_id) return 0;
    for (i = 0; i < s->occupancy_count; ++i) {
        const Occupancy *o = &s->occupancies[i];
        if (strcmp(o->gate_id, gate_id) == 0 &&
            o->start_time <= at && at < o->end_time) return 1;
    }
    return 0;
}

AirportStateStatus airport_state_apply_event(AirportState *s,
                                             const AirportEvent *e)
{
    AirportStateStatus st;
    int i;
    if (!s || !e) return AIRPORT_STATE_INVALID_ARGUMENT;
    if (event_validate(e) != EVENT_MANAGER_OK) return AIRPORT_STATE_INVALID_DATA;

    switch (e->type) {
    case EVENT_FLIGHT_ARRIVED:
        i = find_flight(s, e->flight_id);
        if (i < 0) return AIRPORT_STATE_NOT_FOUND;
        s->flights[i].active = 1;
        return AIRPORT_STATE_OK;
    case EVENT_FLIGHT_DELAYED:
        i = find_flight(s, e->flight_id);
        if (i < 0) return AIRPORT_STATE_NOT_FOUND;
        s->flights[i].estimated_arrival += (time_t)e->delay_minutes * 60;
        return AIRPORT_STATE_OK;
    case EVENT_FLIGHT_CANCELLED:
        return airport_state_set_flight_active(s, e->flight_id, 0);
    case EVENT_GATE_UNAVAILABLE:
        return airport_state_set_gate_status(s, e->gate_id, AIRPORT_GATE_UNAVAILABLE);
    case EVENT_GATE_AVAILABLE:
        return airport_state_set_gate_status(s, e->gate_id, AIRPORT_GATE_AVAILABLE);
    case EVENT_GATE_ASSIGNMENT_REQUESTED:
        st = (find_flight(s, e->flight_id) >= 0)
            ? AIRPORT_STATE_OK : AIRPORT_STATE_NOT_FOUND;
        return st;
    default:
        return AIRPORT_STATE_INVALID_DATA;
    }
}

int airport_state_event_handler(const AirportEvent *e, void *context)
{
    AirportStateStatus st = airport_state_apply_event((AirportState *)context, e);
    return st == AIRPORT_STATE_OK ? 0 : -1;
}
