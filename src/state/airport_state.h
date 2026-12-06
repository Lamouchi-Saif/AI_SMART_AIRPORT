#ifndef AIRPORT_STATE_H
#define AIRPORT_STATE_H

#include <stddef.h>
#include "../common/airport_types.h"
#include "../events/event_types.h"

#define AIRPORT_MAX_FLIGHTS 64
#define AIRPORT_MAX_GATES 32
#define AIRPORT_MAX_OCCUPANCIES 128
#define AIRPORT_MAX_COMPATIBILITIES 256

typedef enum {
    AIRPORT_STATE_OK = 0,
    AIRPORT_STATE_INVALID_ARGUMENT,
    AIRPORT_STATE_NOT_FOUND,
    AIRPORT_STATE_ALREADY_EXISTS,
    AIRPORT_STATE_CAPACITY_REACHED,
    AIRPORT_STATE_INVALID_DATA,
    AIRPORT_STATE_CONFLICT
} AirportStateStatus;

typedef struct {
    Flight flight;
    time_t estimated_arrival;
    int active;
} AirportFlightState;

typedef struct {
    Gate gate;
    char assigned_flight_id[AIRPORT_FLIGHT_ID_SIZE];
} AirportGateState;

/*
 * State container is deliberately NOT internally synchronized.
 * M3/M4 must protect every shared access with the project's chosen
 * mutex/semaphore/monitor. Do not call these functions concurrently
 * without external synchronization.
 */
typedef struct {
    AirportFlightState flights[AIRPORT_MAX_FLIGHTS];
    size_t flight_count;
    AirportGateState gates[AIRPORT_MAX_GATES];
    size_t gate_count;
    Occupancy occupancies[AIRPORT_MAX_OCCUPANCIES];
    size_t occupancy_count;
    GateCompatibility compatibilities[AIRPORT_MAX_COMPATIBILITIES];
    size_t compatibility_count;
} AirportState;

void airport_state_init(AirportState *state);
AirportStateStatus airport_state_add_flight(AirportState *state,
                                            const Flight *flight);
AirportStateStatus airport_state_get_flight(const AirportState *state,
                                            const char *flight_id,
                                            AirportFlightState *out);
AirportStateStatus airport_state_set_estimated_arrival(AirportState *state,
                                                       const char *flight_id,
                                                       time_t estimated_arrival);
AirportStateStatus airport_state_set_flight_active(AirportState *state,
                                                   const char *flight_id,
                                                   int active);
AirportStateStatus airport_state_add_gate(AirportState *state,
                                          const Gate *gate);
AirportStateStatus airport_state_get_gate(const AirportState *state,
                                          const char *gate_id,
                                          AirportGateState *out);
AirportStateStatus airport_state_set_gate_status(AirportState *state,
                                                 const char *gate_id,
                                                 AirportGateStatus status);
AirportStateStatus airport_state_add_compatibility(AirportState *state,
                                                    const GateCompatibility *compatibility);
int airport_state_is_compatible(const AirportState *state,
                                const char *flight_id,
                                const char *gate_id);
AirportStateStatus airport_state_add_occupancy(AirportState *state,
                                               const Occupancy *occupancy);
AirportStateStatus airport_state_release_occupancy(AirportState *state,
                                                   const char *flight_id,
                                                   const char *gate_id);
int airport_state_gate_is_occupied(const AirportState *state,
                                   const char *gate_id,
                                   time_t at_time);
AirportStateStatus airport_state_apply_event(AirportState *state,
                                             const AirportEvent *event);
int airport_state_event_handler(const AirportEvent *event, void *context);

#endif
