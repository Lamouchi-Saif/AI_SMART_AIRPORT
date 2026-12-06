/*
 * Node C - Decision & Scheduling (C / POSIX).
 *
 *   RX  link with Node A: receives DECISION_REQUEST, RESERVE_RESULT
 *   T3  AI prediction workers (sporadic, D = 200 ms). Each request to Node B
 *       has a time budget (default 150 ms); past it, or if Node B is down,
 *       the deterministic fallback (fixed estimation) is used.
 *   T4  decision worker (sporadic, D = 100 ms after release): runs Member 6's
 *       decision engine and asks Node A to reserve (Node A is the only
 *       authority that writes the gate state).
 *
 * --policy fixed : T4 order = static priority per event class, FIFO inside a class
 * --policy ai    : inside a class, highest AI connection risk first
 *
 * Usage: node_decision [--port 5003] [--ai-port 5002] [--policy fixed|ai]
 *                      [--budget-ms 150] [--work-ms 0] [--ai-workers 2]
 *                      [--stats file] [--jobs file] [--quiet]
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../src/decision/decision_engine.h"
#include "../src/net/net.h"
#include "../src/rt/event_queue.h"
#include "../src/rt/rt_clock.h"
#include "../src/rt/rt_stats.h"

#define MAXG 16
#define RISK_CRITICAL 0.80

typedef struct {
    char line[NET_LINE_MAX];      /* original DECISION_REQUEST */
    int64_t rx_ns;
} Raw;

typedef struct {
    char req_id[24], flight[16], reason[32];
    FlightRequest fr;
    GateData gates[MAXG];
    int ngates;
    GatePrediction pred[MAXG];
    int npred;
    double risk, ai_ms, start, end;
    int ai_ok;
    int64_t rx_ns, ready_ns;
} Job;

static NetConn LINK;
static pthread_mutex_t TX = PTHREAD_MUTEX_INITIALIZER, LOG = PTHREAD_MUTEX_INITIALIZER;
static atomic_int RUNNING = 1;
static int AI_PORT = 5002, BUDGET_MS = 150, WORK_MS = 0, QUIET = 0, POLICY_AI = 0;
static atomic_uint SEQ = 0;
static FILE *JOBS;

/* raw requests waiting for T3 (FIFO, monitor) */
static Raw RAWQ[256];
static int RAW_N, RAW_HEAD;
static pthread_mutex_t RAW_LOCK = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t RAW_CV = PTHREAD_COND_INITIALIZER;

/* decided jobs waiting for T4 (FIFO or AI priority) */
static Job JOBQ[256];
static int JOB_N;
static uint64_t JOB_SEQ[256], JOB_NEXT;
static pthread_mutex_t JOB_LOCK = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t JOB_CV = PTHREAD_COND_INITIALIZER;

/* reservation result slot (single T4 worker) */
static pthread_mutex_t RES_LOCK = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t RES_CV = PTHREAD_COND_INITIALIZER;
static char RES_REPLY_TO[24], RES_STATUS[24], RES_GATE[8];
static int RES_READY;

static RtStats ST_T3, ST_T4, ST_AI_RTT, ST_WAIT;
static atomic_int FALLBACKS = 0;

static void logf_(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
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

static int parse_gates(const char *s, GateData g[], int cap)
{
    int n = 0;
    char buf[512], *tok, *save;
    snprintf(buf, sizeof buf, "%s", s);
    for (tok = strtok_r(buf, ";", &save); tok && n < cap; tok = strtok_r(NULL, ";", &save)) {
        int st, cp, est;
        char id[8];
        if (sscanf(tok, "%7[^:]:%d:%d:%d", id, &st, &cp, &est) == 4) {
            memset(&g[n], 0, sizeof g[n]);
            snprintf(g[n].gate_id, sizeof g[n].gate_id, "%s", id);
            g[n].status = st ? GATE_AVAILABLE : GATE_UNAVAILABLE;
            g[n].is_compatible = cp;
            g[n].estimated_occupancy_minutes = est;
            n++;
        }
    }
    return n;
}

static int parse_preds(const char *s, GatePrediction p[], int cap, double ms)
{
    int n = 0;
    char buf[512], *tok, *save;
    snprintf(buf, sizeof buf, "%s", s);
    for (tok = strtok_r(buf, ";", &save); tok && n < cap; tok = strtok_r(NULL, ";", &save)) {
        char id[8];
        int rem;
        double c;
        if (sscanf(tok, "%7[^:]:%d:%lf", id, &rem, &c) == 3 && rem >= 0) {
            snprintf(p[n].gate_id, sizeof p[n].gate_id, "%s", id);
            p[n].predicted_occupancy_minutes = rem;
            p[n].confidence = c;
            p[n].inference_time_ms = ms;
            n++;
        }
    }
    return n;
}

/* Copies the AI-related fields of the request into a PREDICT message. */
static void build_predict(const char *req, const char *id, char *out, size_t cap)
{
    static const char *NUM[] = {"hour", "is_international", "security_queue", "ground_crews", "weather",
                                "arrival_delay_min", "connection_window_min", "gate_distance_m",
                                "connecting_passengers"};
    char flight[16] = "", gates[512] = "", tmp[64];
    size_t i;
    double v;
    msg_get_str(req, "flight", flight, sizeof flight);
    msg_get_str(req, "ai_gates", gates, sizeof gates);
    snprintf(out, cap, "{\"id\":\"%s\",\"type\":\"PREDICT\",\"origin\":\"decision-node\",\"ts_us\":%lld,"
             "\"flight\":\"%s\",\"gates\":\"%s\"", id, (long long)rt_wall_us(), flight, gates);
    for (i = 0; i < sizeof NUM / sizeof *NUM; i++)
        if (msg_get_num(req, NUM[i], &v) == 0) {
            snprintf(tmp, sizeof tmp, ",\"%s\":%g", NUM[i], v);
            strncat(out, tmp, cap - strlen(out) - 1);
        }
    strncat(out, "}", cap - strlen(out) - 1);
}

/* T3 worker: AI prediction with time budget and deterministic fallback. */
static void *ai_worker(void *arg)
{
    NetConn ai;
    int connected = 0;
    (void)arg;
    ai.fd = -1;
    for (;;) {
        Raw r;
        Job j;
        char id[24], msg[NET_LINE_MAX], rep[NET_LINE_MAX], v[512];
        double crit = 0, dl = 0, x;
        int64_t t0, deadline;

        pthread_mutex_lock(&RAW_LOCK);
        while (RAW_N == 0 && atomic_load(&RUNNING)) pthread_cond_wait(&RAW_CV, &RAW_LOCK);
        if (RAW_N == 0) { pthread_mutex_unlock(&RAW_LOCK); break; }
        r = RAWQ[RAW_HEAD];
        RAW_HEAD = (RAW_HEAD + 1) % 256;
        RAW_N--;
        pthread_mutex_unlock(&RAW_LOCK);

        memset(&j, 0, sizeof j);
        j.rx_ns = r.rx_ns;
        j.risk = -1;
        msg_get_str(r.line, "id", j.req_id, sizeof j.req_id);
        msg_get_str(r.line, "flight", j.flight, sizeof j.flight);
        msg_get_str(r.line, "reason", j.reason, sizeof j.reason);
        msg_get_num(r.line, "start", &j.start);
        msg_get_num(r.line, "end", &j.end);
        snprintf(j.fr.flight_id, sizeof j.fr.flight_id, "%s", j.flight);
        msg_get_str(r.line, "current_gate", j.fr.current_gate_id, sizeof j.fr.current_gate_id);
        msg_get_num(r.line, "critical", &crit);
        msg_get_num(r.line, "deadline_min", &dl);
        j.fr.is_critical = (int)crit;
        j.fr.deadline_minutes = (int)dl;
        msg_get_str(r.line, "gates", v, sizeof v);
        j.ngates = parse_gates(v, j.gates, MAXG);

        /* ---- call Node B within the budget ---- */
        t0 = rt_now_ns();
        deadline = t0 + (int64_t)BUDGET_MS * 1000000LL;
        if (!connected) connected = net_connect(&ai, "127.0.0.1", AI_PORT, BUDGET_MS) == 0;
        if (connected) {
            snprintf(id, sizeof id, "C-%06u", atomic_fetch_add(&SEQ, 1) + 1);
            build_predict(r.line, id, msg, sizeof msg);
            if (net_send_line(&ai, msg) != 0) { net_close(&ai); connected = 0; }
            while (connected) {
                int left = (int)((deadline - rt_now_ns()) / 1000000LL);
                char rt[24] = "";
                int n = left > 0 ? net_recv_line(&ai, rep, sizeof rep, left) : 0;
                if (n <= 0) {   /* timeout or closed: drop the link (late replies are stale) */
                    net_close(&ai);
                    connected = 0;
                    break;
                }
                msg_get_str(rep, "reply_to", rt, sizeof rt);
                if (strcmp(rt, id) != 0) continue;           /* stale reply */
                j.ai_ms = (double)(rt_now_ns() - t0) / 1e6;
                if (msg_get_num(rep, "risk", &x) == 0) j.risk = x;
                if (j.risk >= RISK_CRITICAL) j.fr.is_critical = 1;   /* AI marks the situation critical */
                msg_get_str(rep, "predictions", v, sizeof v);
                j.npred = parse_preds(v, j.pred, MAXG, j.ai_ms);
                j.ai_ok = 1;
                rt_stats_add(&ST_AI_RTT, rt_now_ns() - t0);
                break;
            }
        }
        if (!j.ai_ok) {
            atomic_fetch_add(&FALLBACKS, 1);
            j.ai_ms = (double)(rt_now_ns() - t0) / 1e6;
            logf_("[decision] T3 %s: AI unavailable/late after %.1f ms -> deterministic fallback\n", j.flight, j.ai_ms);
        } else {
            logf_("[decision] T3 %s: AI risk=%.3f predictions=%s (%.2f ms)\n", j.flight, j.risk, v, j.ai_ms);
        }
        j.ready_ns = rt_now_ns();
        rt_stats_add(&ST_T3, j.ready_ns - j.rx_ns);

        pthread_mutex_lock(&JOB_LOCK);
        if (JOB_N < 256) { JOB_SEQ[JOB_N] = JOB_NEXT++; JOBQ[JOB_N++] = j; }
        pthread_cond_signal(&JOB_CV);
        pthread_mutex_unlock(&JOB_LOCK);
    }
    if (connected) net_close(&ai);
    return NULL;
}

/* Fixed policy: static priority per event class, FIFO inside a class.
 * AI policy: same classes, but inside a class the job with the highest
 * predicted connection risk goes first. */
static double job_priority(const Job *j)
{
    double cls = !strcmp(j->reason, "gate unavailable") ? 10.0 : 0.0;
    if (!POLICY_AI || j->risk < 0) return cls;
    return cls + j->risk;
}

static int pop_job(Job *out)
{
    int i, best = -1;
    pthread_mutex_lock(&JOB_LOCK);
    while (JOB_N == 0 && atomic_load(&RUNNING)) pthread_cond_wait(&JOB_CV, &JOB_LOCK);
    for (i = 0; i < JOB_N; i++) {
        if (best < 0) { best = i; continue; }
        double a = job_priority(&JOBQ[i]), b = job_priority(&JOBQ[best]);
        if (a > b || (a == b && JOB_SEQ[i] < JOB_SEQ[best])) best = i;
    }
    if (best >= 0) {
        *out = JOBQ[best];
        JOBQ[best] = JOBQ[JOB_N - 1];
        JOB_SEQ[best] = JOB_SEQ[JOB_N - 1];
        JOB_N--;
    }
    pthread_mutex_unlock(&JOB_LOCK);
    return best >= 0 ? 0 : -1;
}

static int gate_score(const Job *j, const GateData *g)
{
    int k;
    for (k = 0; k < j->npred; k++)
        if (!strcmp(j->pred[k].gate_id, g->gate_id) && j->pred[k].confidence >= 0.60)
            return j->pred[k].predicted_occupancy_minutes;
    return g->estimated_occupancy_minutes;
}

/* T4: decision worker. */
static void *decision_worker(void *arg)
{
    (void)arg;
    for (;;) {
        Job j;
        GateDecision d;
        char cand[128] = "", line[NET_LINE_MAX], status[24] = "TIMEOUT", gate[8] = "";
        int k, used[MAXG] = {0}, keep = 0;
        int64_t t_start, resp;
        struct timespec ts;

        if (pop_job(&j) != 0) break;
        t_start = rt_now_ns();
        rt_stats_add(&ST_WAIT, t_start - j.ready_ns);
        d = j.ai_ok ? evaluate_gate_ai(j.fr, j.gates, j.ngates, j.pred, j.npred)
                    : evaluate_gate_fixed(j.fr, j.gates, j.ngates);
        if (WORK_MS > 0) rt_burn_ns((int64_t)WORK_MS * 1000000LL);   /* path + notification work */

        /* A flight keeps its current gate while it is still usable; only a gate
         * failure or an explicit request triggers a new choice. */
        if (strcmp(j.reason, "gate unavailable") && strcmp(j.reason, "gate requested") && j.fr.current_gate_id[0])
            for (k = 0; k < j.ngates; k++)
                if (!strcmp(j.gates[k].gate_id, j.fr.current_gate_id) && j.gates[k].status == GATE_AVAILABLE &&
                    j.gates[k].is_compatible) {
                    snprintf(cand, sizeof cand, "%s", j.gates[k].gate_id);
                    used[k] = 1;
                    keep = 1;
                }
        if (d.action == ACTION_ASSIGN || d.action == ACTION_REASSIGN) {
            for (k = 0; k < j.ngates; k++)
                if (!used[k] && !strcmp(j.gates[k].gate_id, d.selected_gate_id)) {
                    if (cand[0]) strncat(cand, ",", sizeof cand - strlen(cand) - 1);
                    strncat(cand, d.selected_gate_id, sizeof cand - strlen(cand) - 1);
                    used[k] = 1;
                }
        }
        for (;;) {   /* remaining admissible gates, best score first (reservation may refuse) */
            int best = -1;
            for (k = 0; k < j.ngates; k++)
                if (!used[k] && j.gates[k].status == GATE_AVAILABLE && j.gates[k].is_compatible &&
                    (best < 0 || gate_score(&j, &j.gates[k]) < gate_score(&j, &j.gates[best])))
                    best = k;
            if (best < 0) break;
            if (cand[0]) strncat(cand, ",", sizeof cand - strlen(cand) - 1);
            strncat(cand, j.gates[best].gate_id, sizeof cand - strlen(cand) - 1);
            used[best] = 1;
        }

        snprintf(line, sizeof line,
                 "{\"id\":\"C-D%s\",\"type\":\"RESERVE\",\"origin\":\"decision-node\",\"ts_us\":%lld,"
                 "\"reply_to\":\"%s\",\"flight\":\"%s\",\"action\":\"%s\",\"candidates\":\"%s\",\"start\":%.0f,"
                 "\"end\":%.0f,\"used_ai\":%d,\"risk\":%.4f,\"ai_ms\":%.3f,\"priority\":\"%s\"}",
                 j.req_id + 2, (long long)rt_wall_us(), j.req_id, j.flight, keep ? "KEEP" : action_to_string(d.action),
                 cand, j.start, j.end, d.used_ai, j.risk, j.ai_ms, priority_to_string(d.priority));
        pthread_mutex_lock(&RES_LOCK);
        RES_READY = 0;
        snprintf(RES_REPLY_TO, sizeof RES_REPLY_TO, "%s", j.req_id);
        pthread_mutex_unlock(&RES_LOCK);
        pthread_mutex_lock(&TX);
        net_send_line(&LINK, line);
        pthread_mutex_unlock(&TX);

        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += 1;
        pthread_mutex_lock(&RES_LOCK);
        while (!RES_READY && atomic_load(&RUNNING))
            if (pthread_cond_timedwait(&RES_CV, &RES_LOCK, &ts) != 0) break;
        if (RES_READY) { snprintf(status, sizeof status, "%s", RES_STATUS); snprintf(gate, sizeof gate, "%s", RES_GATE); }
        pthread_mutex_unlock(&RES_LOCK);

        resp = rt_now_ns() - j.ready_ns;
        rt_stats_add(&ST_T4, resp);
        logf_("[decision] T4 %s: %s %s (engine: %s, %s, %s, engine gate %s) candidates=%s -> %s %s | T4 response %.2f ms\n",
              j.flight, keep ? "KEEP" : action_to_string(d.action), keep ? j.fr.current_gate_id : d.selected_gate_id,
              priority_to_string(d.priority), d.used_ai ? "AI" : "fixed", d.reason,
              d.selected_gate_id[0] ? d.selected_gate_id : "-", cand, status, gate,
              resp / 1e6);
        if (JOBS) {
            pthread_mutex_lock(&LOG);
            fprintf(JOBS, "%s,%s,%s,%s,%d,%.4f,%.3f,%.3f,%.3f,%.3f,%s,%s\n", j.req_id, j.flight, j.reason,
                    keep ? "KEEP" : action_to_string(d.action), d.used_ai, j.risk, j.ai_ms,
                    (t_start - j.ready_ns) / 1e6, resp / 1e6, (rt_now_ns() - j.rx_ns) / 1e6, status, gate);
            fflush(JOBS);
            pthread_mutex_unlock(&LOG);
        }
    }
    return NULL;
}

static void on_signal(int s) { (void)s; atomic_store(&RUNNING, 0); }

int main(int argc, char **argv)
{
    int port = 5003, workers = 2, lfd, i;
    const char *stats = NULL, *jobs = NULL;
    pthread_t aw[8], dw;
    char line[NET_LINE_MAX];
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--port") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--ai-port") && i + 1 < argc) AI_PORT = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--policy") && i + 1 < argc) POLICY_AI = !strcmp(argv[++i], "ai");
        else if (!strcmp(argv[i], "--budget-ms") && i + 1 < argc) BUDGET_MS = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--work-ms") && i + 1 < argc) WORK_MS = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--ai-workers") && i + 1 < argc) workers = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--stats") && i + 1 < argc) stats = argv[++i];
        else if (!strcmp(argv[i], "--jobs") && i + 1 < argc) jobs = argv[++i];
        else if (!strcmp(argv[i], "--quiet")) QUIET = 1;
    }
    if (workers < 1) workers = 1;
    if (workers > 8) workers = 8;
    {
        struct sigaction sa;                     /* no SA_RESTART: interrupt accept/select */
        memset(&sa, 0, sizeof sa);
        sa.sa_handler = on_signal;
        sigaction(SIGINT, &sa, NULL);
        sigaction(SIGTERM, &sa, NULL);
    }
    rt_stats_init(&ST_T3, "T3 prediction IA", 200 * 1000000LL);
    rt_stats_init(&ST_T4, "T4 decision + reservation", 100 * 1000000LL);
    rt_stats_init(&ST_AI_RTT, "Aller-retour Node C <-> Node B", 0);
    rt_stats_init(&ST_WAIT, "Attente file T4", 0);
    if (jobs && (JOBS = fopen(jobs, "w")))
        fprintf(JOBS, "req_id,flight,reason,action,used_ai,risk,ai_ms,queue_wait_ms,t4_response_ms,node_c_total_ms,status,gate\n");

    lfd = net_listen(port);
    if (lfd < 0) { perror("listen"); return 1; }
    logf_("[decision] Node C listening on 127.0.0.1:%d, policy=%s, AI budget=%d ms, AI node :%d\n", port,
          POLICY_AI ? "ai" : "fixed", BUDGET_MS, AI_PORT);
    if (net_accept(lfd, &LINK) != 0) { perror("accept"); return 1; }
    for (i = 0; i < workers; i++) pthread_create(&aw[i], NULL, ai_worker, NULL);
    pthread_create(&dw, NULL, decision_worker, NULL);

    while (atomic_load(&RUNNING)) {
        char type[32] = "";
        int n = net_recv_line(&LINK, line, sizeof line, 300);
        if (n < 0) break;
        if (n == 0) continue;
        msg_get_str(line, "type", type, sizeof type);
        if (!strcmp(type, "DECISION_REQUEST")) {
            pthread_mutex_lock(&RAW_LOCK);
            if (RAW_N < 256) {
                Raw *r = &RAWQ[(RAW_HEAD + RAW_N) % 256];
                snprintf(r->line, sizeof r->line, "%s", line);
                r->rx_ns = rt_now_ns();
                RAW_N++;
                pthread_cond_signal(&RAW_CV);
            }
            pthread_mutex_unlock(&RAW_LOCK);
        } else if (!strcmp(type, "RESERVE_RESULT")) {
            char rt[24] = "";
            msg_get_str(line, "reply_to", rt, sizeof rt);
            pthread_mutex_lock(&RES_LOCK);
            if (!strcmp(rt, RES_REPLY_TO)) {
                msg_get_str(line, "status", RES_STATUS, sizeof RES_STATUS);
                msg_get_str(line, "gate", RES_GATE, sizeof RES_GATE);
                RES_READY = 1;
                pthread_cond_signal(&RES_CV);
            }
            pthread_mutex_unlock(&RES_LOCK);
        }
    }
    atomic_store(&RUNNING, 0);
    pthread_mutex_lock(&RAW_LOCK); pthread_cond_broadcast(&RAW_CV); pthread_mutex_unlock(&RAW_LOCK);
    pthread_mutex_lock(&JOB_LOCK); pthread_cond_broadcast(&JOB_CV); pthread_mutex_unlock(&JOB_LOCK);
    pthread_mutex_lock(&RES_LOCK); pthread_cond_broadcast(&RES_CV); pthread_mutex_unlock(&RES_LOCK);
    for (i = 0; i < workers; i++) pthread_join(aw[i], NULL);
    pthread_join(dw, NULL);
    if (stats) {
        FILE *f = fopen(stats, "w");
        if (f) {
            fprintf(f, "task,deadline_ms,count,misses,mean_us,p50_us,p99_us,max_us\n");
            rt_stats_csv(&ST_T3, f); rt_stats_csv(&ST_T4, f); rt_stats_csv(&ST_AI_RTT, f); rt_stats_csv(&ST_WAIT, f);
            fprintf(f, "fallbacks,0,%d,0,0,0,0,0\n", atomic_load(&FALLBACKS));
            fclose(f);
        }
    }
    logf_("[decision] stopped, %d AI fallbacks\n", atomic_load(&FALLBACKS));
    if (JOBS) fclose(JOBS);
    net_close(&LINK);
    close(lfd);
    return 0;
}
