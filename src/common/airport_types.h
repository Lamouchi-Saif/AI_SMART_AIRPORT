
#ifndef AIRPORT_TYPES_H
#define AIRPORT_TYPES_H

#include <time.h>

/* Identifiers */
#define AIRPORT_FLIGHT_ID_SIZE 16
#define AIRPORT_GATE_ID_SIZE 8

/* Gate operational status */
typedef enum
{
    AIRPORT_GATE_UNAVAILABLE = 0,
    AIRPORT_GATE_AVAILABLE = 1
} AirportGateStatus;

/* Flight entity */
typedef struct
{
    char flight_id[AIRPORT_FLIGHT_ID_SIZE];
    char current_gate_id[AIRPORT_GATE_ID_SIZE];

    time_t scheduled_arrival;
    time_t scheduled_departure;

    unsigned int passenger_count;
    int is_critical;
} Flight;

/* Gate entity */
typedef struct
{
    char gate_id[AIRPORT_GATE_ID_SIZE];

    AirportGateStatus status;
    unsigned int capacity;
} Gate;

/* Gate occupancy interval */
typedef struct
{
    char flight_id[AIRPORT_FLIGHT_ID_SIZE];
    char gate_id[AIRPORT_GATE_ID_SIZE];

    time_t start_time;
    time_t end_time;
} Occupancy;

/* Flight-gate compatibility relation */
typedef struct
{
    char flight_id[AIRPORT_FLIGHT_ID_SIZE];
    char gate_id[AIRPORT_GATE_ID_SIZE];

    int is_compatible;
} GateCompatibility;

#endif /* AIRPORT_TYPES_H */
