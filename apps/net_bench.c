/*
 * M7 - Communication measurements.
 *  1) sequential PING/PONG round trips to Node A (C) and Node B (Python)
 *  2) pipelined bursts of N messages: mean latency per message vs N
 * Output CSV: target,mode,n,mean_us,p50_us,p99_us,max_us,throughput_msg_s
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/net/net.h"
#include "../src/rt/rt_clock.h"
#include "../src/rt/rt_stats.h"

static RtStats S;

static void bench(FILE *out, const char *name, int port, const char *type, int n, int pipelined)
{
    NetConn c;
    char line[NET_LINE_MAX];
    int64_t *sent = calloc((size_t)n, sizeof *sent), t0;
    int i, got = 0;
    double secs;
    if (!sent || net_connect(&c, "127.0.0.1", port, 1000) != 0) { fprintf(stderr, "%s unreachable\n", name); free(sent); return; }
    rt_stats_init(&S, name, 0);
    t0 = rt_now_ns();
    for (i = 0; i < n; i++) {
        char msg[256];
        snprintf(msg, sizeof msg, "{\"id\":\"N-%d\",\"type\":\"%s\",\"origin\":\"net-bench\",\"ts_us\":%lld}", i, type,
                 (long long)rt_wall_us());
        sent[i] = rt_now_ns();
        net_send_line(&c, msg);
        if (!pipelined) {
            if (net_recv_line(&c, line, sizeof line, 2000) <= 0) break;
            rt_stats_add(&S, rt_now_ns() - sent[i]);
            got++;
        }
    }
    while (pipelined && got < n) {
        char rt[24] = "";
        if (net_recv_line(&c, line, sizeof line, 5000) <= 0) break;
        msg_get_str(line, "reply_to", rt, sizeof rt);
        i = atoi(rt + 2);
        if (i >= 0 && i < n) rt_stats_add(&S, rt_now_ns() - sent[i]);
        got++;
    }
    secs = (double)(rt_now_ns() - t0) / 1e9;
    fprintf(out, "%s,%s,%d,%.1f,%.1f,%.1f,%.1f,%.0f\n", name, pipelined ? "burst" : "sequential", n,
            rt_stats_mean_us(&S), rt_stats_pct_us(&S, 50), rt_stats_pct_us(&S, 99), rt_stats_max_us(&S), got / secs);
    printf("%-14s %-10s n=%-5d mean=%8.1f us p50=%8.1f p99=%8.1f max=%8.1f  %8.0f msg/s\n", name,
           pipelined ? "burst" : "sequential", n, rt_stats_mean_us(&S), rt_stats_pct_us(&S, 50),
           rt_stats_pct_us(&S, 99), rt_stats_max_us(&S), got / secs);
    net_close(&c);
    free(sent);
}

int main(int argc, char **argv)
{
    const char *csv = argc > 1 ? argv[1] : "reports/evidence/net_bench.csv";
    int ns[] = {10, 100, 1000, 5000}, k;
    FILE *out = fopen(csv, "w");
    if (!out) { perror(csv); return 1; }
    fprintf(out, "target,mode,n,mean_us,p50_us,p99_us,max_us,throughput_msg_s\n");
    bench(out, "NodeA-C", 5001, "PING", 1000, 0);
    bench(out, "NodeB-Python", 5002, "PING", 1000, 0);
    for (k = 0; k < 4; k++) bench(out, "NodeA-C", 5001, "PING", ns[k], 1);
    for (k = 0; k < 4; k++) bench(out, "NodeB-Python", 5002, "PING", ns[k], 1);
    fclose(out);
    return 0;
}
