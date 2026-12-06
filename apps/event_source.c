/*
 * Airport Event Source: replays a scenario file to Node A.
 * Line format:  offset_ms  EVENT  HH:MM  flight|-  gate|-  delay|-  queue|-
 * --burst N  sends N GATE_ASSIGNMENT_REQUESTED events (TU800..) first, all at once.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/core/scenario.h"
#include "../src/net/net.h"
#include "../src/rt/rt_clock.h"

static NetConn A;
static unsigned SEQ;

static void send_event(const char *ev, time_t sim, const char *flight, const char *gate, int delay, int queue)
{
    char line[512];
    snprintf(line, sizeof line,
             "{\"id\":\"S-%06u\",\"type\":\"EVENT\",\"origin\":\"event-source\",\"ts_us\":%lld,"
             "\"event\":\"%s\",\"sim_time\":%ld,\"flight\":\"%s\",\"gate\":\"%s\",\"delay\":%d,\"queue\":%d}",
             ++SEQ, (long long)rt_wall_us(), ev, (long)sim, flight, gate, delay, queue);
    net_send_line(&A, line);
}

int main(int argc, char **argv)
{
    const char *file = NULL;
    int port = 5001, burst = 0, i;
    FILE *f;
    char row[256];
    int64_t t0;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--port") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--burst") && i + 1 < argc) burst = atoi(argv[++i]);
        else file = argv[i];
    }
    if (net_connect(&A, "127.0.0.1", port, 2000) != 0) { fprintf(stderr, "Node A unreachable\n"); return 1; }
    for (i = 0; i < burst; i++) {
        char fl[16];
        snprintf(fl, sizeof fl, "TU%03d", 800 + i);
        send_event("GATE_ASSIGNMENT_REQUESTED", SCN_AT(10, 8), fl, "", 0, 0);
    }
    if (file) {
        if (!(f = fopen(file, "r"))) { perror(file); return 1; }
        t0 = rt_now_ns();
        while (fgets(row, sizeof row, f)) {
            long off;
            int hh, mm;
            char ev[40], fl[16], gt[8], dl[8], qu[8];
            if (row[0] == '#' || sscanf(row, "%ld %39s %d:%d %15s %7s %7s %7s", &off, ev, &hh, &mm, fl, gt, dl, qu) != 8)
                continue;
            rt_sleep_until_ns(t0 + off * 1000000LL);
            send_event(ev, SCN_AT(hh, mm), strcmp(fl, "-") ? fl : "", strcmp(gt, "-") ? gt : "",
                       strcmp(dl, "-") ? atoi(dl) : 0, strcmp(qu, "-") ? atoi(qu) : 0);
        }
        fclose(f);
    }
    rt_sleep_until_ns(rt_now_ns() + 200000000LL);   /* let TCP flush before closing */
    net_close(&A);
    return 0;
}
