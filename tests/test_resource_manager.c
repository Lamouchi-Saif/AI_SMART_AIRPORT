/* Tests for the resource manager monitor, the event queue, the scenario and
 * the RM/DM/EDF simulator (values checked against the hand analysis). */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include "../src/core/scenario.h"
#include "../src/resource/resource_manager.h"
#include "../src/rt/event_queue.h"
#include "../src/sched/sched_sim.h"

static AirportState ST;
static ScenarioInfo SI;
static ResourceManager RM;

typedef struct { const char *flight; char gate[8]; RmStatus st; } Req;

static void *grab(void *p)
{
    Req *r = p;
    const char *cand[] = {"G15", "G18"};
    r->st = rm_reserve_first(&RM, r->flight, cand, 2, SCN_AT(13, 0), SCN_AT(14, 0), r->gate);
    return NULL;
}

static void test_rm(void)
{
    AirportFlightState f;
    char g[8];
    const char *only_g12[] = {"G12"};
    AirportEvent e;
    assert(scenario_load(&ST, &SI, 40) == 0);
    assert(rm_init(&RM, &ST, 5) == 0);

    /* TU701 holds G12 [10:20,11:20]; G15 is held by TU650 until 10:30 */
    assert(rm_reserve_gate(&RM, "TU701", "G15", SCN_AT(10, 20), SCN_AT(11, 0)) == RM_CONFLICT);
    assert(rm_get_flight(&RM, "TU701", &f) == 0 && strcmp(f.flight.current_gate_id, "G12") == 0); /* rollback */
    assert(rm_reserve_gate(&RM, "TU701", "G22", SCN_AT(10, 45), SCN_AT(11, 45)) == RM_INCOMPATIBLE);
    /* same gate, new interval (delay) */
    assert(rm_reserve_gate(&RM, "TU701", "G12", SCN_AT(10, 45), SCN_AT(11, 45)) == RM_OK);
    memset(&e, 0, sizeof e);
    snprintf(e.event_id, sizeof e.event_id, "E1");
    snprintf(e.source, sizeof e.source, "test");
    snprintf(e.gate_id, sizeof e.gate_id, "G12");
    e.type = EVENT_GATE_UNAVAILABLE;
    e.timestamp = SCN_AT(10, 6);
    assert(rm_apply_event(&RM, &e) == AIRPORT_STATE_OK);
    assert(rm_reserve_first(&RM, "TU703", only_g12, 1, SCN_AT(12, 0), SCN_AT(12, 30), g) == RM_NO_GATE);
    assert(rm_reserve_gate(&RM, "TU701", "G18", SCN_AT(10, 45), SCN_AT(11, 45)) == RM_OK);
    assert(rm_get_flight(&RM, "TU701", &f) == 0 && strcmp(f.flight.current_gate_id, "G18") == 0);

    /* 8 concurrent requests for the same interval: exactly 2 gates handed out */
    {
        pthread_t th[8];
        Req r[8];
        static const char *F[8] = {"TU800", "TU801", "TU802", "TU803", "TU804", "TU805", "TU806", "TU807"};
        int i, ok = 0;
        for (i = 0; i < 8; i++) { memset(&r[i], 0, sizeof r[i]); r[i].flight = F[i]; pthread_create(&th[i], NULL, grab, &r[i]); }
        for (i = 0; i < 8; i++) pthread_join(th[i], NULL);
        for (i = 0; i < 8; i++) ok += r[i].st == RM_OK;
        assert(ok == 2);
    }
    /* counting semaphore: 5 buses */
    {
        int i;
        for (i = 0; i < 5; i++) assert(rm_bus_acquire(&RM, 10) == RM_OK);
        assert(rm_bus_acquire(&RM, 10) == RM_TIMEOUT);
        rm_bus_release(&RM);
        assert(rm_bus_acquire(&RM, 10) == RM_OK);
        for (i = 0; i < 5; i++) rm_bus_release(&RM);
    }
    rm_destroy(&RM);
    puts("resource manager: ok");
}

static void test_queue(void)
{
    EventQueue q;
    QueuedJob j, out;
    double pr[3] = {0.20, 0.87, 0.65};
    int i;
    for (i = 0; i < 2; i++) {
        int k;
        event_queue_init(&q, i ? QUEUE_PRIORITY : QUEUE_FIFO);
        for (k = 0; k < 3; k++) { memset(&j, 0, sizeof j); j.priority = pr[k]; event_queue_push(&q, &j); }
        assert(event_queue_pop(&q, &out) == 0);
        assert(out.priority == (i ? 0.87 : 0.20));
        event_queue_close(&q);
        event_queue_destroy(&q);
    }
    puts("event queue: ok");
}

static SchedResult R;

static void test_sched(void)
{
    SchedTask s1[3] = {{"T1", 50, 200, 200, 0}, {"T2", 100, 500, 500, 0}, {"T3", 200, 1000, 1000, 0}};
    SchedTask s2[4] = {{"A", 50, 200, 200, 0}, {"B", 40, 500, 100, 0}, {"C", 100, 400, 400, 0}, {"D", 120, 1000, 1000, 0}};
    int Rr[4];
    assert(sched_rta(s1, 3, POLICY_RM, Rr) == 1 && Rr[0] == 50 && Rr[1] == 150 && Rr[2] == 400);
    sched_simulate(s1, 3, POLICY_RM, 10000, &R);
    assert(R.wcrt[0] == 50 && R.wcrt[1] == 150 && R.wcrt[2] == 400);
    assert(sched_rta(s2, 4, POLICY_RM, Rr) == 0 && Rr[1] < 0);
    sched_simulate(s2, 4, POLICY_RM, 10000, &R);
    assert(R.misses[1] > 0);
    assert(sched_rta(s2, 4, POLICY_DM, Rr) == 1);
    sched_simulate(s2, 4, POLICY_DM, 10000, &R);
    assert(R.misses[0] + R.misses[1] + R.misses[2] + R.misses[3] == 0);
    sched_simulate(s2, 4, POLICY_EDF, 10000, &R);
    assert(R.misses[0] + R.misses[1] + R.misses[2] + R.misses[3] == 0);
    puts("scheduler simulator: ok");
}

int main(void)
{
    test_rm();
    test_queue();
    test_sched();
    puts("===== ALL TESTS PASSED =====");
    return 0;
}
