#ifndef RT_CLOCK_H
#define RT_CLOCK_H

#include <stdint.h>
#include <time.h>

/* Monotonic time in nanoseconds: used for every duration / deadline. */
static inline int64_t rt_now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

/* Wall-clock time in microseconds: used only for message timestamps
 * exchanged between nodes (all nodes run on the same host clock). */
static inline int64_t rt_wall_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (int64_t)ts.tv_sec * 1000000LL + ts.tv_nsec / 1000;
}

static inline struct timespec rt_ns_to_ts(int64_t ns)
{
    struct timespec ts;
    ts.tv_sec = (time_t)(ns / 1000000000LL);
    ts.tv_nsec = (long)(ns % 1000000000LL);
    return ts;
}

/* Sleep until an absolute CLOCK_MONOTONIC instant (no drift accumulation). */
static inline void rt_sleep_until_ns(int64_t abs_ns)
{
    struct timespec ts = rt_ns_to_ts(abs_ns);
    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL) != 0) { }
}

/* Busy computation of roughly `ns` nanoseconds (models a task's WCET). */
static inline void rt_burn_ns(int64_t ns)
{
    int64_t end = rt_now_ns() + ns;
    volatile uint64_t x = 0;
    while (rt_now_ns() < end) x++;
    (void)x;
}

#endif
