#ifndef SCENARIO_H
#define SCENARIO_H

#include <time.h>
#include "../state/airport_state.h"

/* Scenario clock: SCN_BASE is 10:00:00 on the simulated day. */
#define SCN_BASE ((time_t)1800000000)
#define SCN_AT(h, m) (SCN_BASE + (time_t)(((h) - 10) * 3600 + (m) * 60))

/* Operational data the AI needs but that Member 1's Flight struct does not
 * carry (kept beside the state, read-only after loading). */
typedef struct {
    char flight_id[AIRPORT_FLIGHT_ID_SIZE];
    int wide;                 /* 1 = wide-body                       */
    int passengers;
    int international;
    int connecting;           /* passengers with a connection        */
    time_t next_departure;    /* connecting flight departure (0: none) */
    int gate_distance_m;      /* walk distance to the connecting gate */
} FlightInfo;

#define SCN_MAX_INFO 64

typedef struct {
    FlightInfo info[SCN_MAX_INFO];
    int count;
} ScenarioInfo;

/* Loads gates, flights, compatibilities and initial occupancies (extra <= 45
 * because of AIRPORT_MAX_COMPATIBILITIES).
 * extra_flights adds TU800.. narrow-body flights without gate (load tests). */
int scenario_load(AirportState *st, ScenarioInfo *si, int extra_flights);
const FlightInfo *scenario_info(const ScenarioInfo *si, const char *flight_id);
/* "HH:MM" of a scenario timestamp. */
const char *scenario_hhmm(time_t t, char buf[8]);

#endif
