/*
 * M5 - RM / DM / EDF study on the airport task sets.
 * 1 tick = 0.1 ms. Outputs CSV files used for the report figures:
 *   <dir>/sched_summary.csv   per set/policy/task: RTA, simulated WCRT, misses
 *   <dir>/sched_timeline.csv  first 200 ms of each schedule (Gantt)
 *   <dir>/sched_load.csv      miss ratio when the load is scaled up
 *   <dir>/sched_random.csv    schedulability ratio of random task sets vs U
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/sched/sched_sim.h"

#define MS 10   /* ticks per millisecond */

static SchedResult R;

static void set_task(SchedTask *t, const char *name, double C, double T, double D, double off)
{
    snprintf(t->name, sizeof t->name, "%s", name);
    t->C = (int)(C * MS + 0.5); t->T = (int)(T * MS + 0.5);
    t->D = (int)(D * MS + 0.5); t->offset = (int)(off * MS + 0.5);
}

static void study(const char *set, const SchedTask *t, int n, int horizon_ms, FILE *sum, FILE *tl)
{
    SchedPolicy p;
    int i, k, Rr[SCHED_MAX_TASKS];
    double U = sched_utilization(t, n);
    printf("\n=== %s : U = %.3f, LL bound(n=%d) = %.3f ===\n", set, U, n, sched_ll_bound(n));
    for (p = POLICY_RM; p <= POLICY_EDF; p++) {
        int ok = p == POLICY_EDF ? -1 : sched_rta(t, n, p, Rr);
        int total_miss = 0;
        sched_simulate(t, n, p, horizon_ms * MS, &R);
        for (i = 0; i < n; i++) total_miss += R.misses[i];
        printf("-- %-3s : analysis %s, simulated misses = %d, preemptions = %d\n", sched_policy_name(p),
               ok < 0 ? "(EDF: U<=1 / density test)" : ok ? "PASS" : "FAIL", total_miss, R.preemptions);
        for (i = 0; i < n; i++) {
            char rbuf[16];
            if (p == POLICY_EDF || t[i].T == 0) snprintf(rbuf, sizeof rbuf, "-");
            else if (Rr[i] < 0) snprintf(rbuf, sizeof rbuf, "> D");
            else snprintf(rbuf, sizeof rbuf, "%.1f ms", Rr[i] / 10.0);
            printf("   %-24s C=%5.1f T=%6.1f D=%6.1f  R_rta=%-9s WCRT_sim=%6.1f ms  jobs=%3d misses=%d\n",
                   t[i].name, t[i].C / 10.0, t[i].T / 10.0, t[i].D / 10.0, rbuf,
                   R.wcrt[i] / 10.0, R.released[i], R.misses[i]);
            fprintf(sum, "%s,%s,%.4f,%s,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%d,%d\n", set, sched_policy_name(p), U,
                    t[i].name, t[i].C / 10.0, t[i].T / 10.0, t[i].D / 10.0,
                    (p == POLICY_EDF || t[i].T == 0 || Rr[i] < 0) ? -1.0 : Rr[i] / 10.0,
                    R.wcrt[i] / 10.0, R.released[i], R.misses[i], R.preemptions);
        }
        for (k = 0; k < R.horizon && k < 200 * MS; k++)
            if (k == 0 || R.timeline[k] != R.timeline[k - 1]) {
                int e = k;
                while (e < R.horizon && e < 200 * MS && R.timeline[e] == R.timeline[k]) e++;
                fprintf(tl, "%s,%s,%.1f,%.1f,%s\n", set, sched_policy_name(p), k / 10.0, e / 10.0,
                        R.timeline[k] < 0 ? "idle" : t[R.timeline[k]].name);
            }
        for (i = 0; i < R.njobs; i++)
            if (R.jobs[i].release < 200 * MS &&
                (R.jobs[i].finish < 0 || R.jobs[i].finish > R.jobs[i].abs_deadline))
                fprintf(tl, "%s,%s,%.1f,%.1f,MISS:%s\n", set, sched_policy_name(p),
                        R.jobs[i].abs_deadline / 10.0, R.jobs[i].abs_deadline / 10.0, t[R.jobs[i].task].name);
    }
}

static unsigned long long rng = 42;
static double urand(void)
{
    rng = rng * 6364136223846793005ULL + 1442695040888963407ULL;
    return (double)(rng >> 11) / 9007199254740992.0;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "reports/evidence";
    char path[512];
    FILE *sum, *tl, *load, *rnd;
    SchedTask s1[3], s2[4], s3[6], sc[3];
    double k;
    int i, j, p;

    snprintf(path, sizeof path, "%s/sched_summary.csv", dir); sum = fopen(path, "w");
    snprintf(path, sizeof path, "%s/sched_timeline.csv", dir); tl = fopen(path, "w");
    snprintf(path, sizeof path, "%s/sched_load.csv", dir); load = fopen(path, "w");
    snprintf(path, sizeof path, "%s/sched_random.csv", dir); rnd = fopen(path, "w");
    if (!sum || !tl || !load || !rnd) { perror("csv"); return 1; }
    fprintf(sum, "set,policy,U,task,C_ms,T_ms,D_ms,R_rta_ms,wcrt_sim_ms,jobs,misses,preemptions\n");
    fprintf(tl, "set,policy,start_ms,end_ms,task\n");
    fprintf(load, "set,scale,U,policy,jobs,misses,miss_ratio\n");
    fprintf(rnd, "U,policy,sets,schedulable,ratio\n");

    /* S1: subject example (milestone 5) */
    set_task(&s1[0], "T1 Evenements critiques", 5, 20, 20, 0);
    set_task(&s1[1], "T2 Files passagers", 10, 50, 50, 0);
    set_task(&s1[2], "T3 Analyse IA", 20, 100, 100, 0);
    study("S1", s1, 3, 1000, sum, tl);

    /* S2: constrained deadline (D < T) where RM and DM differ */
    set_task(&s2[0], "A Surveillance portes", 5, 20, 20, 0);
    set_task(&s2[1], "B Alerte critique", 4, 50, 10, 0);
    set_task(&s2[2], "C Files passagers", 10, 40, 40, 0);
    set_task(&s2[3], "D Analyse IA", 12, 100, 100, 0);
    study("S2", s2, 4, 1000, sum, tl);

    /* S3: S1 + burst of 3 simultaneous gate requests at t = 40 ms (one-shot) */
    memcpy(s3, s1, sizeof s1);
    set_task(&s3[3], "E1 Porte TU701", 6, 0, 30, 40);
    set_task(&s3[4], "E2 Porte TU702", 6, 0, 30, 40);
    set_task(&s3[5], "E3 Porte TU703", 6, 0, 30, 40);
    study("S3", s3, 6, 200, sum, tl);

    /* Load sweep: scale every WCET of S1 and S2 */
    for (k = 0.8; k <= 1.91; k += 0.05) {
        for (j = 0; j < 2; j++) {
            const SchedTask *base = j == 0 ? s1 : s2;
            int n = j == 0 ? 3 : 4;
            SchedTask t[4];
            double U;
            for (i = 0; i < n; i++) { t[i] = base[i]; t[i].C = (int)(base[i].C * k + 0.5); }
            U = sched_utilization(t, n);
            for (p = POLICY_RM; p <= POLICY_EDF; p++) {
                int jobs = 0, miss = 0;
                sched_simulate(t, n, (SchedPolicy)p, 2000 * MS, &R);
                for (i = 0; i < n; i++) { jobs += R.released[i]; miss += R.misses[i]; }
                fprintf(load, "%s,%.2f,%.4f,%s,%d,%d,%.4f\n", j ? "S2" : "S1", k, U,
                        sched_policy_name((SchedPolicy)p), jobs, miss, (double)miss / jobs);
            }
        }
    }

    /* Random implicit-deadline sets (n = 3, periods in {10,20,25,50,100} ms) */
    for (k = 0.60; k <= 1.001; k += 0.05) {
        int ok[3] = {0, 0, 0}, sets = 300;
        for (j = 0; j < sets; j++) {
            double u[3], s = 0;
            for (i = 0; i < 3; i++) { u[i] = urand() + 0.05; s += u[i]; }
            for (i = 0; i < 3; i++) {
                static const int PER[5] = {10, 20, 25, 50, 100};   /* hyperperiod 100 ms */
                int T = PER[(int)(urand() * 5)];
                set_task(&sc[i], "r", 0, T, T, 0);
                sc[i].C = (int)(u[i] / s * k * T * MS);   /* floor: keeps U <= target */
                if (sc[i].C < 1) sc[i].C = 1;
            }
            for (p = POLICY_RM; p <= POLICY_EDF; p++) {
                int miss = 0;
                sched_simulate(sc, 3, (SchedPolicy)p, 200 * MS, &R);   /* 2 hyperperiods, synchronous release */
                for (i = 0; i < 3; i++) miss += R.misses[i];
                ok[p] += miss == 0;
            }
        }
        for (p = POLICY_RM; p <= POLICY_EDF; p++)
            fprintf(rnd, "%.2f,%s,%d,%d,%.4f\n", k, sched_policy_name((SchedPolicy)p), sets, ok[p], (double)ok[p] / sets);
    }
    fclose(sum); fclose(tl); fclose(load); fclose(rnd);
    printf("\nCSV written to %s\n", dir);
    return 0;
}
