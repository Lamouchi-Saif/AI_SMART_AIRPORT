#include "rt_stats.h"
#include <stdio.h>
#include <stdlib.h>

void rt_stats_init(RtStats *s, const char *name, int64_t deadline_ns)
{
    s->name = name;
    s->deadline_ns = deadline_ns;
    s->count = 0;
    s->misses = 0;
    pthread_mutex_init(&s->lock, NULL);
}

void rt_stats_add(RtStats *s, int64_t r)
{
    pthread_mutex_lock(&s->lock);
    if (s->count < RT_STATS_MAX_SAMPLES) s->samples[s->count] = r;
    s->count++;
    if (s->deadline_ns > 0 && r > s->deadline_ns) s->misses++;
    pthread_mutex_unlock(&s->lock);
}

static int cmp64(const void *a, const void *b)
{
    int64_t x = *(const int64_t *)a, y = *(const int64_t *)b;
    return (x > y) - (x < y);
}

static size_t n_samples(const RtStats *s)
{
    return s->count < RT_STATS_MAX_SAMPLES ? s->count : RT_STATS_MAX_SAMPLES;
}

double rt_stats_pct_us(RtStats *s, double pct)
{
    size_t n, idx;
    double v;
    pthread_mutex_lock(&s->lock);
    n = n_samples(s);
    if (n == 0) { pthread_mutex_unlock(&s->lock); return 0.0; }
    qsort(s->samples, n, sizeof(int64_t), cmp64);
    idx = (size_t)((pct / 100.0) * (double)(n - 1) + 0.5);
    v = (double)s->samples[idx] / 1e3;
    pthread_mutex_unlock(&s->lock);
    return v;
}

double rt_stats_mean_us(RtStats *s)
{
    size_t i, n;
    double acc = 0;
    pthread_mutex_lock(&s->lock);
    n = n_samples(s);
    for (i = 0; i < n; i++) acc += (double)s->samples[i];
    pthread_mutex_unlock(&s->lock);
    return n ? acc / (double)n / 1e3 : 0.0;
}

double rt_stats_max_us(RtStats *s) { return rt_stats_pct_us(s, 100.0); }

void rt_stats_csv(RtStats *s, void *file)
{
    fprintf((FILE *)file, "%s,%.1f,%zu,%zu,%.1f,%.1f,%.1f,%.1f\n", s->name,
            (double)s->deadline_ns / 1e6, s->count, s->misses, rt_stats_mean_us(s),
            rt_stats_pct_us(s, 50), rt_stats_pct_us(s, 99), rt_stats_max_us(s));
}
