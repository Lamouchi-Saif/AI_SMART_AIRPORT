#ifndef RT_STATS_H
#define RT_STATS_H

#include <stddef.h>
#include <stdint.h>
#include <pthread.h>

#define RT_STATS_MAX_SAMPLES 20000

/* Response-time statistics of one task (thread-safe). */
typedef struct {
    const char *name;
    int64_t deadline_ns;
    size_t count;
    size_t misses;
    int64_t samples[RT_STATS_MAX_SAMPLES];
    pthread_mutex_t lock;
} RtStats;

void rt_stats_init(RtStats *s, const char *name, int64_t deadline_ns);
void rt_stats_add(RtStats *s, int64_t response_ns);
/* Percentile (0..100) in microseconds over recorded samples. */
double rt_stats_pct_us(RtStats *s, double pct);
double rt_stats_mean_us(RtStats *s);
double rt_stats_max_us(RtStats *s);
/* One CSV line: name,deadline_ms,count,misses,mean_us,p50_us,p99_us,max_us */
void rt_stats_csv(RtStats *s, void *file);

#endif
