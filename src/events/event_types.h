
#ifndef EVENT_TYPES_H
#define EVENT_TYPES_H

#include <stdint.h>
#include <time.h>

#include "../common/airport_types.h"

#define EVENT_ID_SIZE 32
#define EVENT_SOURCE_SIZE 32

typedef enum
{
    EVENT_FLIGHT_ARRIVED = 0,
    EVENT_FLIGHT_DELAYED,
    EVENT_FLIGHT_CANCELLED,
    EVENT_GATE_UNAVAILABLE,
    EVENT_GATE_AVAILABLE,
    EVENT_GATE_ASSIGNMENT_REQUESTED
} AirportEventType;

typedef struct
{
    char event_id[EVENT_ID_SIZE];
    AirportEventType type;

    char source[EVENT_SOURCE_SIZE];

    time_t timestamp;

    char flight_id[AIRPORT_FLIGHT_ID_SIZE];
    char gate_id[AIRPORT_GATE_ID_SIZE];

    int delay_minutes;
} AirportEvent;

#endif /* EVENT_TYPES_H */
