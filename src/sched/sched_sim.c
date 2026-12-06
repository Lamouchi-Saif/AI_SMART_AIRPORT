#include "sched_sim.h"
#include <math.h>
#include <string.h>

const char *sched_policy_name(SchedPolicy p)
{
    return p == POLICY_RM ? "RM" : p == POLICY_DM ? "DM" : "EDF";
}

double sched_utilization(const SchedTask *t, int n)
{
    double u = 0;
    int i;
    for (i = 0; i < n; i++) if (t[i].T > 0) u += (double)t[i].C / t[i].T;
    return u;
}

double sched_ll_bound(int n) { return n * (pow(2.0, 1.0 / n) - 1.0); }

/* Fixed priority key: smaller = more urgent. Ties broken by index. */
static int fp_key(const SchedTask *t, SchedPolicy p)
{
    if (p == POLICY_RM) return t->T > 0 ? t->T : t->D;
    return t->D;
}

static int higher(const SchedTask *t, int a, int b, SchedPolicy p)
{
    int ka = fp_key(&t[a], p), kb = fp_key(&t[b], p);
    return ka < kb || (ka == kb && a < b);
}

int sched_rta(const SchedTask *t, int n, SchedPolicy p, int R[])
{
    int i, j, ok = 1;
    for (i = 0; i < n; i++) {
        long r = t[i].C, prev = -1;
        if (t[i].T <= 0) { R[i] = -1; continue; }
        while (r != prev && r <= t[i].D) {
            prev = r;
            r = t[i].C;
            for (j = 0; j < n; j++)
                if (j != i && t[j].T > 0 && higher(t, j, i, p))
                    r += (long)ceil((double)prev / t[j].T) * t[j].C;
        }
        R[i] = r <= t[i].D ? (int)r : -1;
        if (R[i] < 0) ok = 0;
    }
    return ok;
}

static int better(const SchedTask *t, const SchedJob *a, const SchedJob *b, SchedPolicy p)
{
    if (p == POLICY_EDF) {
        if (a->abs_deadline != b->abs_deadline) return a->abs_deadline < b->abs_deadline;
        if (a->release != b->release) return a->release < b->release;
        return a->task < b->task;
    }
    if (a->task != b->task) return higher(t, a->task, b->task, p);
    return a->release < b->release;
}

void sched_simulate(const SchedTask *t, int n, SchedPolicy p, int horizon, SchedResult *r)
{
    int now, i, running = -1;
    memset(r, 0, sizeof(*r));
    if (horizon > SCHED_MAX_HORIZON) horizon = SCHED_MAX_HORIZON;
    r->horizon = horizon;

    for (now = 0; now < horizon; now++) {
        int best = -1;
        /* releases */
        for (i = 0; i < n; i++) {
            int rel = now - t[i].offset;
            int is_rel = t[i].T > 0 ? (rel >= 0 && rel % t[i].T == 0) : (rel == 0);
            if (is_rel && r->njobs < SCHED_MAX_JOBS) {
                SchedJob *j = &r->jobs[r->njobs++];
                j->task = i; j->release = now; j->abs_deadline = now + t[i].D;
                j->remaining = t[i].C; j->finish = -1;
                r->released[i]++;
            }
        }
        /* pick the most urgent ready job */
        for (i = 0; i < r->njobs; i++) {
            SchedJob *j = &r->jobs[i];
            if (j->remaining > 0 && (best < 0 || better(t, j, &r->jobs[best], p))) best = i;
        }
        if (best >= 0 && running >= 0 && running != best && r->jobs[running].remaining > 0)
            r->preemptions++;
        running = best;
        r->timeline[now] = best >= 0 ? (short)r->jobs[best].task : -1;
        if (best >= 0 && --r->jobs[best].remaining == 0) {
            SchedJob *j = &r->jobs[best];
            int resp = now + 1 - j->release;
            j->finish = now + 1;
            if (resp > r->wcrt[j->task]) r->wcrt[j->task] = resp;
            if (j->finish > j->abs_deadline) r->misses[j->task]++;
        }
    }
    /* unfinished jobs whose deadline is inside the horizon are misses too */
    for (i = 0; i < r->njobs; i++) {
        SchedJob *j = &r->jobs[i];
        if (j->finish < 0 && j->abs_deadline <= horizon) {
            r->misses[j->task]++;
            if (horizon - j->release > r->wcrt[j->task]) r->wcrt[j->task] = horizon - j->release;
        }
    }
}
