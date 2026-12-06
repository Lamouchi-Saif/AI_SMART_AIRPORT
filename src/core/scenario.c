#include "scenario.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *id;
    int ah, am, dh, dm;        /* scheduled arrival / departure        */
    int wide, pax, intl, critical, connecting, nh, nm, dist;
    const char *gate;          /* initial gate or NULL                 */
} Row;

/* TU650 / TU655 are the flights currently occupying G15 / G18. */
static const Row ROWS[] = {
    {"TU650",  9, 15, 10, 30, 1, 290, 1, 0,  0,  0,  0,   0, "G15"},
    {"TU655",  9, 40, 10, 40, 0, 150, 0, 0,  0,  0,  0,   0, "G18"},
    {"TU701", 10, 20, 11, 20, 1, 240, 1, 0, 35, 11, 15, 450, "G12"},
    {"TU702", 10, 35, 11, 15, 0, 150, 0, 0, 20, 11, 20, 300, "G20"},
    {"TU703", 10, 50, 11, 35, 0, 170, 1, 0, 28, 11, 40, 700, NULL},
};
static const char *GATES[] = {"G12", "G15", "G18", "G20", "G22"};

static void cp(char *d, size_t n, const char *s) { (void)snprintf(d, n, "%s", s); }

static int add_info(ScenarioInfo *si, const char *id, int wide, int pax, int intl,
                    int conn, time_t next, int dist)
{
    FlightInfo *fi;
    if (si->count >= SCN_MAX_INFO) return -1;
    fi = &si->info[si->count++];
    memset(fi, 0, sizeof(*fi));
    cp(fi->flight_id, sizeof fi->flight_id, id);
    fi->wide = wide; fi->passengers = pax; fi->international = intl;
    fi->connecting = conn; fi->next_departure = next; fi->gate_distance_m = dist;
    return 0;
}

static int compat(AirportState *st, const char *f, const char *g, int ok)
{
    GateCompatibility c;
    memset(&c, 0, sizeof c);
    cp(c.flight_id, sizeof c.flight_id, f);
    cp(c.gate_id, sizeof c.gate_id, g);
    c.is_compatible = ok;
    return airport_state_add_compatibility(st, &c) == AIRPORT_STATE_OK ? 0 : -1;
}

int scenario_load(AirportState *st, ScenarioInfo *si, int extra)
{
    size_t i, g;
    int k;
    airport_state_init(st);
    memset(si, 0, sizeof(*si));
    for (g = 0; g < sizeof GATES / sizeof *GATES; g++) {
        Gate gt;
        memset(&gt, 0, sizeof gt);
        cp(gt.gate_id, sizeof gt.gate_id, GATES[g]);
        gt.status = AIRPORT_GATE_AVAILABLE;
        gt.capacity = g < 3 ? 350 : 200;           /* G20/G22: narrow-body only */
        if (airport_state_add_gate(st, &gt) != AIRPORT_STATE_OK) return -1;
    }
    for (i = 0; i < sizeof ROWS / sizeof *ROWS; i++) {
        const Row *r = &ROWS[i];
        Flight f;
        memset(&f, 0, sizeof f);
        cp(f.flight_id, sizeof f.flight_id, r->id);
        f.scheduled_arrival = SCN_AT(r->ah, r->am);
        f.scheduled_departure = SCN_AT(r->dh, r->dm);
        f.passenger_count = (unsigned)r->pax;
        f.is_critical = r->critical;
        if (airport_state_add_flight(st, &f) != AIRPORT_STATE_OK) return -1;
        add_info(si, r->id, r->wide, r->pax, r->intl, r->connecting,
                 r->connecting ? SCN_AT(r->nh, r->nm) : 0, r->dist);
        for (g = 0; g < sizeof GATES / sizeof *GATES; g++)
            if (compat(st, r->id, GATES[g], g < 3 || !r->wide) != 0) return -1;
        if (r->gate) {
            Occupancy o;
            memset(&o, 0, sizeof o);
            cp(o.flight_id, sizeof o.flight_id, r->id);
            cp(o.gate_id, sizeof o.gate_id, r->gate);
            o.start_time = f.scheduled_arrival;
            o.end_time = f.scheduled_departure;
            if (airport_state_add_occupancy(st, &o) != AIRPORT_STATE_OK) return -1;
        }
    }
    for (k = 0; k < extra; k++) {                   /* load-test flights */
        Flight f;
        char id[16];
        snprintf(id, sizeof id, "TU%03d", 800 + k);
        memset(&f, 0, sizeof f);
        cp(f.flight_id, sizeof f.flight_id, id);
        f.scheduled_arrival = SCN_AT(12, 0) + (time_t)k * 1200;   /* after the scenario flights */
        f.scheduled_departure = f.scheduled_arrival + 45 * 60;
        f.passenger_count = (unsigned)(120 + (k * 7) % 70);
        if (airport_state_add_flight(st, &f) != AIRPORT_STATE_OK) return -1;
        add_info(si, id, 0, (int)f.passenger_count, k % 2, (k * 5) % 40,
                 f.scheduled_arrival + (time_t)(30 + (k * 11) % 70) * 60, 200 + (k * 97) % 900);
        for (g = 0; g < sizeof GATES / sizeof *GATES; g++)
            if (compat(st, id, GATES[g], 1) != 0) return -1;
    }
    return 0;
}

const FlightInfo *scenario_info(const ScenarioInfo *si, const char *id)
{
    int i;
    for (i = 0; i < si->count; i++)
        if (strcmp(si->info[i].flight_id, id) == 0) return &si->info[i];
    return NULL;
}

const char *scenario_hhmm(time_t t, char buf[8])
{
    long m = (long)(t - SCN_BASE) / 60 + 600;
    snprintf(buf, 8, "%02ld:%02ld", (m / 60) % 24, m % 60);
    return buf;
}
