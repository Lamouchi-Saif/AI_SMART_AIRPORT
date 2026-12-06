/*
 * M4 - Concurrent gate reservation: race condition vs synchronisation.
 *
 * Scenario (subject, milestone 4): G12 is unavailable, G15 and G18 are free.
 * TU701 and TU702 ask for a gate at the same instant (pthread barrier).
 * Each request does: search the first free gate -> compute (window) -> write.
 *
 *   unsafe    : no synchronisation (check-then-act race)
 *   mutex     : pthread mutex around search + write
 *   semaphore : counting semaphore = number of free gates + binary semaphore
 *               protecting the search/update critical section
 *   monitor   : project Resource Manager (mutex + condvar monitor around the
 *               real AirportState, re-validates status/compat/overlap)
 *
 * A second experiment uses a counting semaphore for a pool of 5 buses.
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../src/resource/resource_manager.h"
#include "../src/rt/rt_clock.h"

#define NGATES 3
#define MAX_FLIGHTS 4

typedef enum { MODE_UNSAFE, MODE_MUTEX, MODE_SEM, MODE_MONITOR } Mode;
static const char *MODE_NAME[] = {"unsafe", "mutex", "semaphore", "monitor"};
static const char *GATES[NGATES] = {"G12", "G15", "G18"};
static const char *FLIGHTS[MAX_FLIGHTS] = {"TU701", "TU702", "TU703", "TU704"};

typedef struct {
    int available[NGATES];
    char owner[NGATES][16];
    pthread_mutex_t mtx;
    sem_t sem_cs;         /* binary semaphore: critical section          */
    sem_t sem_free;       /* counting semaphore: number of free gates     */
    pthread_barrier_t start;
    ResourceManager rm;
    AirportState st;
    Mode mode;
    int window_us;
    char chosen[MAX_FLIGHTS][8];
} Trial;

typedef struct { Trial *t; int idx; } Arg;

static void window(int us)
{
    if (us > 0) rt_burn_ns((int64_t)us * 1000);   /* decision computation */
}

static int find_free(Trial *t)
{
    int g;
    for (g = 0; g < NGATES; g++)
        if (t->available[g] && t->owner[g][0] == '\0') return g;
    return -1;
}

static void *request(void *p)
{
    Arg *a = p;
    Trial *t = a->t;
    const char *flight = FLIGHTS[a->idx];
    int g;
    pthread_barrier_wait(&t->start);

    switch (t->mode) {
    case MODE_UNSAFE:
        g = find_free(t);
        window(t->window_us);
        if (g >= 0) { snprintf(t->owner[g], 16, "%s", flight); snprintf(t->chosen[a->idx], 8, "%s", GATES[g]); }
        break;
    case MODE_MUTEX:
        pthread_mutex_lock(&t->mtx);
        g = find_free(t);
        window(t->window_us);
        if (g >= 0) { snprintf(t->owner[g], 16, "%s", flight); snprintf(t->chosen[a->idx], 8, "%s", GATES[g]); }
        pthread_mutex_unlock(&t->mtx);
        break;
    case MODE_SEM:
        if (sem_trywait(&t->sem_free) != 0) break;          /* no gate left: give up */
        sem_wait(&t->sem_cs);
        g = find_free(t);
        window(t->window_us);
        if (g >= 0) { snprintf(t->owner[g], 16, "%s", flight); snprintf(t->chosen[a->idx], 8, "%s", GATES[g]); }
        sem_post(&t->sem_cs);
        break;
    case MODE_MONITOR: {
        const char *cand[NGATES] = {"G12", "G15", "G18"};
        char out[8] = "";
        window(t->window_us);   /* decision computed outside the lock */
        if (rm_reserve_first(&t->rm, flight, cand, NGATES, 1800000000, 1800003600, out) == RM_OK)
            snprintf(t->chosen[a->idx], 8, "%s", out);
        break;
    }
    }
    return NULL;
}

static void setup_state(Trial *t, int nflights)
{
    int i, j;
    airport_state_init(&t->st);
    for (i = 0; i < NGATES; i++) {
        Gate g; memset(&g, 0, sizeof g);
        snprintf(g.gate_id, sizeof g.gate_id, "%s", GATES[i]);
        g.status = i == 0 ? AIRPORT_GATE_UNAVAILABLE : AIRPORT_GATE_AVAILABLE;
        g.capacity = 300;
        airport_state_add_gate(&t->st, &g);
    }
    for (i = 0; i < nflights; i++) {
        Flight f; memset(&f, 0, sizeof f);
        snprintf(f.flight_id, sizeof f.flight_id, "%s", FLIGHTS[i]);
        f.scheduled_arrival = 1800000000; f.scheduled_departure = 1800003600;
        airport_state_add_flight(&t->st, &f);
        for (j = 0; j < NGATES; j++) {
            GateCompatibility c; memset(&c, 0, sizeof c);
            snprintf(c.flight_id, sizeof c.flight_id, "%s", FLIGHTS[i]);
            snprintf(c.gate_id, sizeof c.gate_id, "%s", GATES[j]);
            c.is_compatible = 1;
            airport_state_add_compatibility(&t->st, &c);
        }
    }
}

/* Returns number of gates given to more than one flight in this trial. */
static int run_trial(Trial *t, Mode mode, int nflights, int window_us)
{
    pthread_t th[MAX_FLIGHTS];
    Arg args[MAX_FLIGHTS];
    int i, j, dup = 0;

    memset(t->owner, 0, sizeof t->owner);
    memset(t->chosen, 0, sizeof t->chosen);
    t->available[0] = 0; t->available[1] = 1; t->available[2] = 1;
    t->mode = mode; t->window_us = window_us;
    sem_init(&t->sem_cs, 0, 1);
    sem_init(&t->sem_free, 0, 2);
    pthread_barrier_init(&t->start, NULL, (unsigned)nflights);
    if (mode == MODE_MONITOR) { setup_state(t, nflights); rm_init(&t->rm, &t->st, 5); }

    for (i = 0; i < nflights; i++) { args[i].t = t; args[i].idx = i; pthread_create(&th[i], NULL, request, &args[i]); }
    for (i = 0; i < nflights; i++) pthread_join(th[i], NULL);

    for (i = 0; i < nflights; i++)
        for (j = i + 1; j < nflights; j++)
            if (t->chosen[i][0] && strcmp(t->chosen[i], t->chosen[j]) == 0) dup++;
    if (mode == MODE_MONITOR) rm_destroy(&t->rm);
    pthread_barrier_destroy(&t->start);
    sem_destroy(&t->sem_cs); sem_destroy(&t->sem_free);
    return dup;
}

/* ---------------- Buses: counting semaphore ---------------- */
typedef struct {
    int use_sem;
    sem_t buses;
    atomic_int in_use;
    atomic_int max_in_use;
    int unsafe_counter;
    pthread_mutex_t m;
} BusPool;

static void *passenger_group(void *p)
{
    BusPool *b = p;
    int now, prev;
    if (b->use_sem) sem_wait(&b->buses);
    else {                                 /* naive: test the counter, then take */
        while (b->unsafe_counter >= 5) rt_burn_ns(10000);
        rt_burn_ns(20000);
        b->unsafe_counter++;
    }
    now = atomic_fetch_add(&b->in_use, 1) + 1;
    prev = atomic_load(&b->max_in_use);
    while (now > prev && !atomic_compare_exchange_weak(&b->max_in_use, &prev, now)) { }
    rt_burn_ns(2000000);                   /* 2 ms transfer */
    atomic_fetch_sub(&b->in_use, 1);
    if (b->use_sem) sem_post(&b->buses);
    else b->unsafe_counter--;
    return NULL;
}

static int bus_run(int use_sem, int groups)
{
    pthread_t th[64];
    BusPool b;
    int i;
    memset(&b, 0, sizeof b);
    b.use_sem = use_sem;
    sem_init(&b.buses, 0, 5);
    for (i = 0; i < groups; i++) pthread_create(&th[i], NULL, passenger_group, &b);
    for (i = 0; i < groups; i++) pthread_join(th[i], NULL);
    sem_destroy(&b.buses);
    return atomic_load(&b.max_in_use);
}

int main(int argc, char **argv)
{
    int trials = argc > 1 ? atoi(argv[1]) : 5000;
    const char *csv = argc > 2 ? argv[2] : "reports/evidence/sync_results.csv";
    int windows[] = {0, 20, 100};
    int nfl[] = {2, 4};
    FILE *f = fopen(csv, "w");
    Trial *t = calloc(1, sizeof *t);
    int m, w, k, i;

    if (!f || !t) { perror("init"); return 1; }
    pthread_mutex_init(&t->mtx, NULL);
    fprintf(f, "experiment,mode,flights,window_us,trials,conflict_trials,conflict_rate,mean_trial_us\n");
    printf("== Gate reservation: %d trials per configuration ==\n", trials);
    printf("%-10s %-7s %-9s %-15s %-8s %s\n", "mode", "flights", "window_us", "conflict_trials", "rate", "mean_us");
    for (k = 0; k < 2; k++)
        for (w = 0; w < 3; w++)
            for (m = MODE_UNSAFE; m <= MODE_MONITOR; m++) {
                int conflicts = 0;
                int64_t t0 = rt_now_ns();
                for (i = 0; i < trials; i++) conflicts += run_trial(t, (Mode)m, nfl[k], windows[w]) > 0;
                double mean = (double)(rt_now_ns() - t0) / trials / 1e3;
                printf("%-10s %-7d %-9d %-15d %-8.4f %.1f\n", MODE_NAME[m], nfl[k], windows[w],
                       conflicts, (double)conflicts / trials, mean);
                fprintf(f, "gates,%s,%d,%d,%d,%d,%.5f,%.1f\n", MODE_NAME[m], nfl[k], windows[w],
                        trials, conflicts, (double)conflicts / trials, mean);
            }

    printf("\n== Bus pool (5 buses, 20 passenger groups, 50 runs) ==\n");
    for (m = 0; m < 2; m++) {
        int worst = 0, over = 0;
        for (i = 0; i < 50; i++) { int mx = bus_run(m, 20); if (mx > worst) worst = mx; if (mx > 5) over++; }
        printf("%-10s max simultaneous buses = %d, runs exceeding 5 = %d/50\n",
               m ? "semaphore" : "unsafe", worst, over);
        fprintf(f, "buses,%s,20,0,50,%d,%.5f,%d\n", m ? "semaphore" : "unsafe", over, over / 50.0, worst);
    }

    /* Illustrative single trace with the monitor (what the report shows). */
    run_trial(t, MODE_MONITOR, 2, 100);
    printf("\nMonitor trace: TU701 -> %s, TU702 -> %s\n", t->chosen[0][0] ? t->chosen[0] : "-",
           t->chosen[1][0] ? t->chosen[1] : "-");
    fclose(f);
    free(t);
    return 0;
}
