/*
 * Node A - Airport Core (C / POSIX).
 *
 * Owns the airport state (Member 1's State Manager) behind the Resource
 * Manager monitor. Threads:
 *   T0  event acquisition  (aperiodic, one thread per event-source link)
 *   T1  flight monitor     (periodic 100 ms, D = 100 ms)
 *   T2  gate/queue monitor (periodic 500 ms, D = 500 ms)
 *   RX  decision link      (receives RESERVE requests from Node C and performs
 *                           the synchronised reservation)
 * Usage: node_core [--port 5001] [--decision-port 5003] [--extra N] [--queue N]
 *                  [--duration S] [--csv file] [--stats file] [--quiet]
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../src/core/scenario.h"
#include "../src/events/event_manager.h"
#include "../src/net/net.h"
#include "../src/resource/resource_manager.h"
#include "../src/rt/rt_clock.h"
#include "../src/rt/rt_stats.h"

static AirportState STATE;
static ScenarioInfo INFO;
static ResourceManager RM;
static NetConn DEC;                       /* link to Node C */
static pthread_mutex_t DEC_TX = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t LOG = PTHREAD_MUTEX_INITIALIZER;
static atomic_int RUNNING = 1;
static atomic_uint MSG_SEQ = 0;
static int QUIET = 0;
static FILE *CSV;

/* Operational context updated by events (protected by RM.lock). */
static int SECURITY_QUEUE = 40, GROUND_CREWS = 2;
static double WEATHER = 0.6;
static time_t SIM_NOW = SCN_AT(10, 0);

static RtStats ST_T0, ST_T1, ST_T2, ST_RES, ST_E2E;

/* Pending decisions: event id -> wall-clock instant the event was emitted. */
#define PEND_MAX 512
typedef struct { char req_id[24]; char event_id[32]; char flight[16]; int64_t event_ts_us; int64_t rx_ns; } Pending;
static Pending PEND[PEND_MAX];
static int NPEND;
static pthread_mutex_t PEND_LOCK = PTHREAD_MUTEX_INITIALIZER;

static void logf_(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void logf_(const char *fmt, ...)
{
    va_list ap;
    if (QUIET) return;
    pthread_mutex_lock(&LOG);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    fflush(stdout);
    pthread_mutex_unlock(&LOG);
}

static void next_id(char *buf, size_t n)
{
    snprintf(buf, n, "A-%06u", atomic_fetch_add(&MSG_SEQ, 1) + 1);
}

static void try_fifo(const char *name, int prio)
{
    struct sched_param sp;
    int r;
    sp.sched_priority = prio;
    r = pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp);
    logf_("[core] %s: SCHED_FIFO prio %d %s\n", name, prio,
          r == 0 ? "enabled" : "refused (no CAP_SYS_NICE) -> SCHED_OTHER");
}

static int send_dec(const char *line)
{
    int r;
    pthread_mutex_lock(&DEC_TX);
    r = DEC.fd >= 0 ? net_send_line(&DEC, line) : -1;
    pthread_mutex_unlock(&DEC_TX);
    return r;
}

/* Build and send a DECISION_REQUEST for `flight` (T0 context). */
static int request_decision(const char *flight, const char *event_id, int64_t event_ts_us,
                            const char *reason)
{
    FlightRequest fr;
    GateData gd[AIRPORT_MAX_GATES];
    AirportFlightState fs;
    const FlightInfo *fi = scenario_info(&INFO, flight);
    char gates[512] = "", aig[512] = "", id[24], line[NET_LINE_MAX], hh[8];
    int n = 0, i, deadline, queue, crews;
    double weather;
    time_t now, eta, dur;
    size_t j;

    pthread_mutex_lock(&RM.lock);
    now = SIM_NOW;
    queue = SECURITY_QUEUE; crews = GROUND_CREWS; weather = WEATHER;
    if (airport_state_get_flight(&STATE, flight, &fs) != AIRPORT_STATE_OK || !fi) {
        pthread_mutex_unlock(&RM.lock);
        return -1;
    }
    eta = fs.estimated_arrival;
    dur = fs.flight.scheduled_departure - fs.flight.scheduled_arrival;
    deadline = eta > now ? (int)((eta - now) / 60) : 0;
    pthread_mutex_unlock(&RM.lock);

    if (rm_build_decision_inputs(&RM, flight, deadline, now, &fr, gd, AIRPORT_MAX_GATES, &n) != 0)
        return -1;

    /* gates = id:status:compat:fixed_estimate ; ai_gates = occupant features */
    pthread_mutex_lock(&RM.lock);
    for (i = 0; i < n; i++) {
        char item[96], occ[96];
        const char *occupant = NULL;
        time_t occ_start = 0;
        snprintf(item, sizeof item, "%s%.7s:%d:%d:%d", i ? ";" : "", gd[i].gate_id,
                 gd[i].status == GATE_AVAILABLE, gd[i].is_compatible, gd[i].estimated_occupancy_minutes);
        strncat(gates, item, sizeof gates - strlen(gates) - 1);
        for (j = 0; j < STATE.occupancy_count; j++) {
            const Occupancy *o = &STATE.occupancies[j];
            if (strcmp(o->gate_id, gd[i].gate_id) == 0 && strcmp(o->flight_id, flight) != 0 &&
                o->start_time <= now && o->end_time > now - 3600) {
                occupant = o->flight_id; occ_start = o->start_time; break;
            }
        }
        if (occupant) {
            const FlightInfo *oi = scenario_info(&INFO, occupant);
            AirportFlightState of;
            int odelay = 0;
            if (airport_state_get_flight(&STATE, occupant, &of) == AIRPORT_STATE_OK)
                odelay = (int)((of.estimated_arrival - of.flight.scheduled_arrival) / 60);
            snprintf(occ, sizeof occ, "%s%.7s:%d:%d:%d:%ld:%d:%d", i ? ";" : "", gd[i].gate_id,
                     oi ? oi->wide : 0, oi ? oi->passengers : 150, odelay, (long)((now - occ_start) / 60),
                     oi ? oi->international : 1, (int)(10 + (occ_start - SCN_BASE) / 3600 - (occ_start < SCN_BASE)));
        } else {
            snprintf(occ, sizeof occ, "%s%.7s:-", i ? ";" : "", gd[i].gate_id);
        }
        strncat(aig, occ, sizeof aig - strlen(aig) - 1);
    }
    pthread_mutex_unlock(&RM.lock);

    next_id(id, sizeof id);
    snprintf(line, sizeof line,
             "{\"id\":\"%s\",\"type\":\"DECISION_REQUEST\",\"origin\":\"airport-core\",\"ts_us\":%lld,"
             "\"event_id\":\"%s\",\"event_ts_us\":%lld,\"reason\":\"%s\",\"flight\":\"%s\",\"current_gate\":\"%s\","
             "\"deadline_min\":%d,\"critical\":%d,\"sim_now\":%ld,\"start\":%ld,\"end\":%ld,"
             "\"gates\":\"%s\",\"ai_gates\":\"%s\",\"hour\":%d,\"is_international\":%d,\"security_queue\":%d,"
             "\"ground_crews\":%d,\"weather\":%.2f,\"arrival_delay_min\":%ld,\"connection_window_min\":%ld,"
             "\"gate_distance_m\":%d,\"connecting_passengers\":%d}",
             id, (long long)rt_wall_us(), event_id, (long long)event_ts_us, reason, flight, fr.current_gate_id,
             deadline, fr.is_critical, (long)now, (long)eta, (long)(eta + dur), gates, aig,
             (int)(10 + (now - SCN_BASE) / 3600), fi->international, queue, crews, weather,
             (long)((eta - fs.flight.scheduled_arrival) / 60),
             fi->next_departure ? (long)((fi->next_departure - fs.flight.scheduled_arrival) / 60) : 120L,
             fi->gate_distance_m, fi->connecting);

    pthread_mutex_lock(&PEND_LOCK);
    if (NPEND < PEND_MAX) {
        Pending *p = &PEND[NPEND++];
        snprintf(p->req_id, sizeof p->req_id, "%s", id);
        snprintf(p->event_id, sizeof p->event_id, "%s", event_id);
        snprintf(p->flight, sizeof p->flight, "%s", flight);
        p->event_ts_us = event_ts_us;
        p->rx_ns = rt_now_ns();
    }
    pthread_mutex_unlock(&PEND_LOCK);
    logf_("[core] %s -> Node C: DECISION_REQUEST %s (%s, ETA %s, gates %s)\n", id, flight, reason,
          scenario_hhmm(eta, hh), gates);
    return send_dec(line);
}

static int parse_event_type(const char *s, AirportEventType *t)
{
    static const char *N[] = {"FLIGHT_ARRIVED", "FLIGHT_DELAYED", "FLIGHT_CANCELLED",
                              "GATE_UNAVAILABLE", "GATE_AVAILABLE", "GATE_ASSIGNMENT_REQUESTED"};
    int i;
    for (i = 0; i < 6; i++) if (strcmp(s, N[i]) == 0) { *t = (AirportEventType)i; return 0; }
    return -1;
}

/* T0: one event from the event source. */
static void handle_event(const char *line, NetConn *src)
{
    AirportEvent e;
    char kind[40] = "", id[32] = "", hh[8];
    double sim = 0, ts = 0, v = 0;
    int64_t t0 = rt_now_ns();
    memset(&e, 0, sizeof e);
    msg_get_str(line, "event", kind, sizeof kind);
    msg_get_str(line, "id", id, sizeof id);
    msg_get_num(line, "sim_time", &sim);
    msg_get_num(line, "ts_us", &ts);

    if (strcmp(kind, "SECURITY_QUEUE") == 0) {            /* context event */
        msg_get_num(line, "queue", &v);
        pthread_mutex_lock(&RM.lock);
        SECURITY_QUEUE = (int)v;
        if (sim > SIM_NOW) SIM_NOW = (time_t)sim;
        pthread_mutex_unlock(&RM.lock);
        logf_("[core] %s %s SECURITY_QUEUE = %d passengers\n", scenario_hhmm((time_t)sim, hh), id, (int)v);
        rt_stats_add(&ST_T0, rt_now_ns() - t0);
        {   /* delayed flights with connecting passengers are affected: refresh them */
            char affected[AIRPORT_MAX_FLIGHTS][16];
            int na = 0, k;
            size_t i;
            pthread_mutex_lock(&RM.lock);
            for (i = 0; i < STATE.flight_count; i++) {
                const AirportFlightState *f = &STATE.flights[i];
                const FlightInfo *fi = scenario_info(&INFO, f->flight.flight_id);
                if (f->active && fi && fi->connecting > 0 && f->estimated_arrival > SIM_NOW &&
                    f->estimated_arrival > f->flight.scheduled_arrival)
                    snprintf(affected[na++], 16, "%s", f->flight.flight_id);
            }
            pthread_mutex_unlock(&RM.lock);
            for (k = 0; k < na; k++) request_decision(affected[k], id, (int64_t)ts, "security queue");
        }
        return;
    }
    if (parse_event_type(kind, &e.type) != 0) { logf_("[core] unknown event %s\n", kind); return; }
    snprintf(e.event_id, sizeof e.event_id, "%s", id);
    snprintf(e.source, sizeof e.source, "event-source");
    e.timestamp = (time_t)sim;
    msg_get_str(line, "flight", e.flight_id, sizeof e.flight_id);
    msg_get_str(line, "gate", e.gate_id, sizeof e.gate_id);
    if (msg_get_num(line, "delay", &v) == 0) e.delay_minutes = (int)v;

    if (event_validate(&e) != EVENT_MANAGER_OK || rm_apply_event(&RM, &e) != AIRPORT_STATE_OK) {
        logf_("[core] %s rejected by Event/State Manager\n", id);
        net_send_line(src, "{\"type\":\"NACK\"}");
        return;
    }
    pthread_mutex_lock(&RM.lock);
    if (e.timestamp > SIM_NOW) SIM_NOW = e.timestamp;
    pthread_mutex_unlock(&RM.lock);
    rt_stats_add(&ST_T0, rt_now_ns() - t0);
    logf_("[core] %s %s %s %s%s%s\n", scenario_hhmm(e.timestamp, hh), id, kind, e.flight_id, e.gate_id,
          e.type == EVENT_FLIGHT_DELAYED ? " (delay)" : "");

    switch (e.type) {
    case EVENT_FLIGHT_DELAYED:
    case EVENT_GATE_ASSIGNMENT_REQUESTED:
        request_decision(e.flight_id, id, (int64_t)ts,
                         e.type == EVENT_FLIGHT_DELAYED ? "flight delayed" : "gate requested");
        break;
    case EVENT_GATE_UNAVAILABLE: {             /* every flight holding this gate */
        size_t i;
        char affected[AIRPORT_MAX_OCCUPANCIES][16];
        int na = 0, k;
        pthread_mutex_lock(&RM.lock);
        for (i = 0; i < STATE.occupancy_count; i++)
            if (strcmp(STATE.occupancies[i].gate_id, e.gate_id) == 0 && STATE.occupancies[i].end_time > SIM_NOW)
                snprintf(affected[na++], 16, "%s", STATE.occupancies[i].flight_id);
        pthread_mutex_unlock(&RM.lock);
        for (k = 0; k < na; k++) request_decision(affected[k], id, (int64_t)ts, "gate unavailable");
        break;
    }
    default:
        break;
    }
}

static void *source_thread(void *p)
{
    NetConn *c = p;
    char line[NET_LINE_MAX], type[32];
    while (atomic_load(&RUNNING) && net_recv_line(c, line, sizeof line, 500) >= 0) {
        if (!line[0]) continue;
        type[0] = '\0';
        msg_get_str(line, "type", type, sizeof type);
        if (strcmp(type, "EVENT") == 0) handle_event(line, c);
        else if (strcmp(type, "PING") == 0) {
            char id[32] = "", rep[160];
            msg_get_str(line, "id", id, sizeof id);
            snprintf(rep, sizeof rep, "{\"id\":\"A-PONG\",\"type\":\"PONG\",\"origin\":\"airport-core\",\"ts_us\":%lld,\"reply_to\":\"%s\"}",
                     (long long)rt_wall_us(), id);
            net_send_line(c, rep);
        }
        line[0] = '\0';
    }
    net_close(c);
    free(c);
    return NULL;
}

/* RX: RESERVE from Node C -> synchronised reservation -> RESERVE_RESULT. */
static void *decision_rx(void *arg)
{
    char line[NET_LINE_MAX];
    (void)arg;
    while (atomic_load(&RUNNING)) {
        char type[32] = "", flight[16] = "", cand[128] = "", reply_to[24] = "", action[16] = "",
             gate[8] = "", rep[512], hs[8], he[8];
        const char *list[AIRPORT_MAX_GATES];
        char *tok, *save;
        double start = 0, end = 0, used_ai = 0, risk = -1, ai_ms = 0;
        int n = 0, i, r = net_recv_line(&DEC, line, sizeof line, 500);
        RmStatus st;
        int64_t t0;
        Pending pend;
        int found = 0;
        if (r < 0) break;
        if (r == 0) continue;
        msg_get_str(line, "type", type, sizeof type);
        if (strcmp(type, "RESERVE") != 0) continue;
        t0 = rt_now_ns();
        msg_get_str(line, "flight", flight, sizeof flight);
        msg_get_str(line, "candidates", cand, sizeof cand);
        msg_get_str(line, "reply_to", reply_to, sizeof reply_to);
        msg_get_str(line, "action", action, sizeof action);
        msg_get_num(line, "start", &start);
        msg_get_num(line, "end", &end);
        msg_get_num(line, "used_ai", &used_ai);
        msg_get_num(line, "risk", &risk);
        msg_get_num(line, "ai_ms", &ai_ms);
        for (tok = strtok_r(cand, ",", &save); tok && n < AIRPORT_MAX_GATES; tok = strtok_r(NULL, ",", &save))
            list[n++] = tok;
        st = n ? rm_reserve_first(&RM, flight, list, n, (time_t)start, (time_t)end, gate) : RM_NO_GATE;
        rt_stats_add(&ST_RES, rt_now_ns() - t0);

        pthread_mutex_lock(&PEND_LOCK);
        for (i = 0; i < NPEND; i++)
            if (strcmp(PEND[i].req_id, reply_to) == 0) { pend = PEND[i]; PEND[i] = PEND[--NPEND]; found = 1; break; }
        pthread_mutex_unlock(&PEND_LOCK);

        snprintf(rep, sizeof rep, "{\"id\":\"A-R%s\",\"type\":\"RESERVE_RESULT\",\"origin\":\"airport-core\",\"ts_us\":%lld,"
                 "\"reply_to\":\"%s\",\"flight\":\"%s\",\"status\":\"%s\",\"gate\":\"%s\"}",
                 reply_to + 2, (long long)rt_wall_us(), reply_to, flight, rm_status_str(st), gate);
        send_dec(rep);
        if (found) {
            int64_t e2e_us = rt_wall_us() - pend.event_ts_us;
            rt_stats_add(&ST_E2E, e2e_us * 1000);
            logf_("[core] DECISION %s %s -> %s %s [%s-%s] ai=%d risk=%.2f | event->decision %.2f ms\n",
                  pend.event_id, flight, st == RM_OK ? gate : "-", rm_status_str(st),
                  scenario_hhmm((time_t)start, hs), scenario_hhmm((time_t)end, he), (int)used_ai, risk,
                  e2e_us / 1000.0);
            if (CSV) {
                pthread_mutex_lock(&LOG);
                fprintf(CSV, "%s,%s,%s,%s,%s,%d,%.4f,%.3f,%.3f\n", pend.event_id, flight, action,
                        st == RM_OK ? gate : "", rm_status_str(st), (int)used_ai, risk, ai_ms, e2e_us / 1000.0);
                fflush(CSV);
                pthread_mutex_unlock(&LOG);
            }
        }
    }
    return NULL;
}

/* T1: periodic flight monitor - flags flights whose gate became invalid. */
static void *flight_monitor(void *arg)
{
    int64_t period = 100 * 1000000LL, next = rt_now_ns();
    (void)arg;
    try_fifo("T1 flight monitor", 80);
    while (atomic_load(&RUNNING)) {
        int64_t release = next;
        size_t i;
        int flagged = 0;
        pthread_mutex_lock(&RM.lock);
        for (i = 0; i < STATE.flight_count; i++) {
            const AirportFlightState *f = &STATE.flights[i];
            AirportGateState g;
            if (!f->active || !f->flight.current_gate_id[0]) continue;
            if (airport_state_get_gate(&STATE, f->flight.current_gate_id, &g) == AIRPORT_STATE_OK &&
                g.gate.status != AIRPORT_GATE_AVAILABLE)
                flagged++;
        }
        pthread_mutex_unlock(&RM.lock);
        (void)flagged;
        rt_stats_add(&ST_T1, rt_now_ns() - release);
        next += period;
        rt_sleep_until_ns(next);
    }
    return NULL;
}

/* T2: periodic gate / passenger-queue monitor (occupancy summary). */
static void *gate_monitor(void *arg)
{
    int64_t period = 500 * 1000000LL, next = rt_now_ns();
    (void)arg;
    try_fifo("T2 gate/queue monitor", 70);
    while (atomic_load(&RUNNING)) {
        int64_t release = next;
        size_t i;
        int busy = 0;
        pthread_mutex_lock(&RM.lock);
        for (i = 0; i < STATE.gate_count; i++)
            busy += airport_state_gate_is_occupied(&STATE, STATE.gates[i].gate.gate_id, SIM_NOW);
        pthread_mutex_unlock(&RM.lock);
        (void)busy;
        rt_stats_add(&ST_T2, rt_now_ns() - release);
        next += period;
        rt_sleep_until_ns(next);
    }
    return NULL;
}

static void on_signal(int s) { (void)s; atomic_store(&RUNNING, 0); }

int main(int argc, char **argv)
{
    int port = 5001, dport = 5003, extra = 40, duration = 0, lfd, i;
    const char *csv = NULL, *stats = NULL;
    pthread_t t1, t2, rx;
    int64_t t_end;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--port") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--decision-port") && i + 1 < argc) dport = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--extra") && i + 1 < argc) extra = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--duration") && i + 1 < argc) duration = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--csv") && i + 1 < argc) csv = argv[++i];
        else if (!strcmp(argv[i], "--stats") && i + 1 < argc) stats = argv[++i];
        else if (!strcmp(argv[i], "--queue") && i + 1 < argc) SECURITY_QUEUE = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--quiet")) QUIET = 1;
    }
    {
        struct sigaction sa;                     /* no SA_RESTART: interrupt accept/select */
        memset(&sa, 0, sizeof sa);
        sa.sa_handler = on_signal;
        sigaction(SIGINT, &sa, NULL);
        sigaction(SIGTERM, &sa, NULL);
    }
    if (scenario_load(&STATE, &INFO, extra) != 0 || rm_init(&RM, &STATE, 5) != 0) {
        fprintf(stderr, "scenario load failed\n");
        return 1;
    }
    rt_stats_init(&ST_T0, "T0 acquisition evenement", 0);
    rt_stats_init(&ST_T1, "T1 surveillance vols", 100 * 1000000LL);
    rt_stats_init(&ST_T2, "T2 surveillance portes/files", 500 * 1000000LL);
    rt_stats_init(&ST_RES, "Reservation (section critique)", 0);
    rt_stats_init(&ST_E2E, "Evenement -> decision (bout en bout)", 0);
    if (csv && (CSV = fopen(csv, "w")))
        fprintf(CSV, "event_id,flight,action,gate,status,used_ai,risk,ai_ms,e2e_ms\n");

    if (net_connect(&DEC, "127.0.0.1", dport, 2000) != 0) {
        fprintf(stderr, "[core] cannot reach Node C on port %d\n", dport);
        return 1;
    }
    lfd = net_listen(port);
    if (lfd < 0) { perror("listen"); return 1; }
    logf_("[core] Node A ready on 127.0.0.1:%d, linked to Node C :%d, %zu flights, %zu gates\n",
          port, dport, STATE.flight_count, STATE.gate_count);
    pthread_create(&t1, NULL, flight_monitor, NULL);
    pthread_create(&t2, NULL, gate_monitor, NULL);
    pthread_create(&rx, NULL, decision_rx, NULL);

    t_end = duration > 0 ? rt_now_ns() + (int64_t)duration * 1000000000LL : 0;
    while (atomic_load(&RUNNING) && (!t_end || rt_now_ns() < t_end)) {
        struct timeval tv = {0, 200000};
        fd_set fs;
        FD_ZERO(&fs);
        FD_SET(lfd, &fs);
        if (select(lfd + 1, &fs, NULL, NULL, &tv) > 0) {
            NetConn *c = malloc(sizeof *c);
            pthread_t th;
            if (c && net_accept(lfd, c) == 0) {
                pthread_create(&th, NULL, source_thread, c);
                pthread_detach(th);
            } else free(c);
        }
    }
    atomic_store(&RUNNING, 0);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    pthread_join(rx, NULL);
    if (stats) {
        FILE *f = fopen(stats, "w");
        if (f) {
            fprintf(f, "task,deadline_ms,count,misses,mean_us,p50_us,p99_us,max_us\n");
            rt_stats_csv(&ST_T0, f); rt_stats_csv(&ST_T1, f); rt_stats_csv(&ST_T2, f);
            rt_stats_csv(&ST_RES, f); rt_stats_csv(&ST_E2E, f);
            fclose(f);
        }
    }
    logf_("[core] stopped: %lu reservations, %lu refusals\n", RM.reservations, RM.refusals);
    if (CSV) fclose(CSV);
    close(lfd);
    return 0;
}
