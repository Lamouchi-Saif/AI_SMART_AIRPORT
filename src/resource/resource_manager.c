#define _POSIX_C_SOURCE 200809L
#include "resource_manager.h"
#include "../integration/decision_adapter.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

int rm_init(ResourceManager *rm, AirportState *state, unsigned int buses)
{
    if (!rm || !state) return -1;
    memset(rm, 0, sizeof(*rm));
    rm->state = state;
    rm->bus_count = buses;
    if (pthread_mutex_init(&rm->lock, NULL) != 0) return -1;
    if (pthread_cond_init(&rm->changed, NULL) != 0) return -1;
    return sem_init(&rm->buses, 0, buses);
}

void rm_destroy(ResourceManager *rm)
{
    pthread_mutex_destroy(&rm->lock);
    pthread_cond_destroy(&rm->changed);
    sem_destroy(&rm->buses);
}

/* Caller holds rm->lock. */
static RmStatus reserve_locked(ResourceManager *rm, const char *flight_id,
                               const char *gate_id, time_t start, time_t end)
{
    AirportGateState g;
    AirportFlightState f;
    Occupancy o, prev;
    int had_prev = 0;
    AirportStateStatus st;

    if (airport_state_get_gate(rm->state, gate_id, &g) != AIRPORT_STATE_OK ||
        airport_state_get_flight(rm->state, flight_id, &f) != AIRPORT_STATE_OK)
        return RM_NOT_FOUND;
    if (g.gate.status != AIRPORT_GATE_AVAILABLE) return RM_GATE_UNAVAILABLE;
    if (!airport_state_is_compatible(rm->state, flight_id, gate_id)) return RM_INCOMPATIBLE;

    /* Re-assignment: free the previous gate inside the same critical section,
     * and put it back if the new reservation is refused. */
    memset(&prev, 0, sizeof(prev));
    if (f.flight.current_gate_id[0] != '\0') {   /* same gate = new interval */
        size_t i;
        for (i = 0; i < rm->state->occupancy_count; i++)
            if (strcmp(rm->state->occupancies[i].flight_id, flight_id) == 0 &&
                strcmp(rm->state->occupancies[i].gate_id, f.flight.current_gate_id) == 0) {
                prev = rm->state->occupancies[i];
                had_prev = 1;
                break;
            }
        if (had_prev)
            (void)airport_state_release_occupancy(rm->state, flight_id, prev.gate_id);
    }

    memset(&o, 0, sizeof(o));
    (void)snprintf(o.flight_id, sizeof(o.flight_id), "%s", flight_id);
    (void)snprintf(o.gate_id, sizeof(o.gate_id), "%s", gate_id);
    o.start_time = start;
    o.end_time = end;
    st = airport_state_add_occupancy(rm->state, &o);   /* overlap check */
    if (st != AIRPORT_STATE_OK && had_prev)
        (void)airport_state_add_occupancy(rm->state, &prev);
    if (st == AIRPORT_STATE_CONFLICT) return RM_CONFLICT;
    if (st != AIRPORT_STATE_OK) return RM_INVALID_ARGUMENT;
    return RM_OK;
}

RmStatus rm_reserve_gate(ResourceManager *rm, const char *flight_id,
                         const char *gate_id, time_t start, time_t end)
{
    RmStatus st;
    if (!rm || !flight_id || !gate_id || end <= start) return RM_INVALID_ARGUMENT;
    pthread_mutex_lock(&rm->lock);
    st = reserve_locked(rm, flight_id, gate_id, start, end);
    if (st == RM_OK) { rm->reservations++; pthread_cond_broadcast(&rm->changed); }
    else rm->refusals++;
    pthread_mutex_unlock(&rm->lock);
    return st;
}

RmStatus rm_reserve_first(ResourceManager *rm, const char *flight_id,
                          const char *const candidates[], int n,
                          time_t start, time_t end, char *out_gate)
{
    int i;
    RmStatus st = RM_NO_GATE;
    if (!rm || !flight_id || !candidates || n <= 0 || !out_gate) return RM_INVALID_ARGUMENT;
    pthread_mutex_lock(&rm->lock);
    for (i = 0; i < n; i++) {
        st = reserve_locked(rm, flight_id, candidates[i], start, end);
        if (st == RM_OK) {
            (void)snprintf(out_gate, GATE_ID_SIZE, "%s", candidates[i]);
            rm->reservations++;
            pthread_cond_broadcast(&rm->changed);
            break;
        }
    }
    if (st != RM_OK) { rm->refusals++; st = RM_NO_GATE; }
    pthread_mutex_unlock(&rm->lock);
    return st;
}

AirportStateStatus rm_apply_event(ResourceManager *rm, const AirportEvent *e)
{
    AirportStateStatus st;
    pthread_mutex_lock(&rm->lock);
    st = airport_state_apply_event(rm->state, e);
    pthread_cond_broadcast(&rm->changed);
    pthread_mutex_unlock(&rm->lock);
    return st;
}

int rm_build_decision_inputs(ResourceManager *rm, const char *flight_id,
                             int deadline_minutes, time_t now,
                             FlightRequest *fr, GateData gates[], int cap,
                             int *count)
{
    int r;
    pthread_mutex_lock(&rm->lock);
    r = airport_state_build_decision_inputs(rm->state, flight_id, deadline_minutes,
                                            now, fr, gates, cap, count);
    pthread_mutex_unlock(&rm->lock);
    return r;
}

int rm_get_flight(ResourceManager *rm, const char *flight_id, AirportFlightState *out)
{
    AirportStateStatus st;
    pthread_mutex_lock(&rm->lock);
    st = airport_state_get_flight(rm->state, flight_id, out);
    pthread_mutex_unlock(&rm->lock);
    return st == AIRPORT_STATE_OK ? 0 : -1;
}

RmStatus rm_bus_acquire(ResourceManager *rm, int timeout_ms)
{
    struct timespec ts;
    if (timeout_ms < 0) {
        while (sem_wait(&rm->buses) != 0) { if (errno != EINTR) return RM_INVALID_ARGUMENT; }
        return RM_OK;
    }
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += timeout_ms / 1000;
    ts.tv_nsec += (long)(timeout_ms % 1000) * 1000000L;
    if (ts.tv_nsec >= 1000000000L) { ts.tv_sec++; ts.tv_nsec -= 1000000000L; }
    while (sem_timedwait(&rm->buses, &ts) != 0) {
        if (errno == ETIMEDOUT) return RM_TIMEOUT;
        if (errno != EINTR) return RM_INVALID_ARGUMENT;
    }
    return RM_OK;
}

void rm_bus_release(ResourceManager *rm) { sem_post(&rm->buses); }

const char *rm_status_str(RmStatus s)
{
    switch (s) {
    case RM_OK: return "OK";
    case RM_INVALID_ARGUMENT: return "INVALID_ARGUMENT";
    case RM_GATE_UNAVAILABLE: return "GATE_UNAVAILABLE";
    case RM_INCOMPATIBLE: return "INCOMPATIBLE";
    case RM_CONFLICT: return "CONFLICT";
    case RM_NOT_FOUND: return "NOT_FOUND";
    case RM_NO_GATE: return "NO_GATE";
    case RM_TIMEOUT: return "TIMEOUT";
    default: return "UNKNOWN";
    }
}
