#ifndef RESOURCE_MANAGER_H
#define RESOURCE_MANAGER_H

#include <pthread.h>
#include <semaphore.h>
#include "../state/airport_state.h"
#include "../decision/decision_engine.h"

/*
 * Resource Manager = monitor around the (non thread-safe) AirportState.
 *
 *  - `lock` (mutex) protects every read/write of the state: one critical
 *    section covers "check status + compatibility + overlap" AND "write the
 *    occupancy", so two threads can never reserve the same gate for
 *    overlapping intervals (check-then-act is atomic).
 *  - `changed` (condition variable) wakes threads waiting for a gate.
 *  - `buses` (POSIX counting semaphore) models the pool of apron buses.
 */
typedef enum {
    RM_OK = 0,
    RM_INVALID_ARGUMENT,
    RM_GATE_UNAVAILABLE,
    RM_INCOMPATIBLE,
    RM_CONFLICT,
    RM_NOT_FOUND,
    RM_NO_GATE,
    RM_TIMEOUT
} RmStatus;

typedef struct {
    AirportState *state;
    pthread_mutex_t lock;
    pthread_cond_t changed;
    sem_t buses;
    unsigned int bus_count;
    unsigned long reservations;
    unsigned long refusals;
} ResourceManager;

int rm_init(ResourceManager *rm, AirportState *state, unsigned int buses);
void rm_destroy(ResourceManager *rm);

/* Atomically re-validate and reserve `gate` for [start, end). If the flight
 * already holds another gate it is released in the same critical section
 * (re-assignment). */
RmStatus rm_reserve_gate(ResourceManager *rm, const char *flight_id,
                         const char *gate_id, time_t start, time_t end);

/* Search the candidate list in order and reserve the first valid gate, all in
 * one critical section. `out_gate` receives the gate (size >= GATE_ID_SIZE). */
RmStatus rm_reserve_first(ResourceManager *rm, const char *flight_id,
                          const char *const candidates[], int n,
                          time_t start, time_t end, char *out_gate);

/* Locked wrappers around Member 1's state API. */
AirportStateStatus rm_apply_event(ResourceManager *rm, const AirportEvent *e);
int rm_build_decision_inputs(ResourceManager *rm, const char *flight_id,
                             int deadline_minutes, time_t now,
                             FlightRequest *fr, GateData gates[], int cap,
                             int *count);
int rm_get_flight(ResourceManager *rm, const char *flight_id, AirportFlightState *out);

/* Counting semaphore for buses; timeout_ms < 0 waits forever. */
RmStatus rm_bus_acquire(ResourceManager *rm, int timeout_ms);
void rm_bus_release(ResourceManager *rm);

const char *rm_status_str(RmStatus s);

#endif
