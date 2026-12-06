#ifndef SCHED_SIM_H
#define SCHED_SIM_H

/*
 * Discrete-time, preemptive, single-processor scheduling simulator.
 * Time unit = 1 tick (the demo uses 1 tick = 0.1 ms, so integers can
 * represent fractional milliseconds after load scaling).
 */
#define SCHED_MAX_TASKS 16
#define SCHED_MAX_JOBS 4096
#define SCHED_MAX_HORIZON 200000

typedef enum { POLICY_RM = 0, POLICY_DM, POLICY_EDF } SchedPolicy;

typedef struct {
    char name[24];
    int C;          /* WCET (ticks)                                  */
    int T;          /* period or minimum inter-arrival (ticks); 0 = one-shot */
    int D;          /* relative deadline (ticks)                     */
    int offset;     /* first release                                 */
} SchedTask;

typedef struct {
    int task;
    int release, abs_deadline, remaining, finish;   /* finish = -1 if not done */
} SchedJob;

typedef struct {
    int horizon;
    short timeline[SCHED_MAX_HORIZON];   /* task index or -1 idle */
    SchedJob jobs[SCHED_MAX_JOBS];
    int njobs;
    int misses[SCHED_MAX_TASKS];
    int released[SCHED_MAX_TASKS];
    int wcrt[SCHED_MAX_TASKS];           /* worst observed response time */
    int preemptions;
} SchedResult;

const char *sched_policy_name(SchedPolicy p);
double sched_utilization(const SchedTask *t, int n);
double sched_ll_bound(int n);
/* Response-time analysis for fixed priorities (RM if policy=RM, DM if DM).
 * Writes R_i (or -1 if R_i > D_i) for each periodic task. Returns 1 if all pass. */
int sched_rta(const SchedTask *t, int n, SchedPolicy p, int R[]);
void sched_simulate(const SchedTask *t, int n, SchedPolicy p, int horizon, SchedResult *r);

#endif
