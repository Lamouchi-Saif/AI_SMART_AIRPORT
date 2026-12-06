#ifndef EVENT_QUEUE_H
#define EVENT_QUEUE_H

#include <pthread.h>
#include <stdint.h>
#include "../events/event_types.h"

#define EVENT_QUEUE_CAPACITY 256

/* How waiting jobs are ordered when a worker takes the next one. */
typedef enum {
    QUEUE_FIFO = 0,       /* arrival order                                  */
    QUEUE_PRIORITY        /* highest `priority` first, FIFO among equals    */
} QueueOrder;

typedef struct {
    AirportEvent event;
    int64_t release_ns;   /* CLOCK_MONOTONIC instant the job was released   */
    int64_t deadline_ns;  /* absolute deadline                              */
    double priority;      /* fixed class priority or AI-derived urgency     */
    double risk;          /* AI connection risk attached to the job, or -1  */
    uint64_t seq;
} QueuedJob;

/* Monitor: a mutex protects the buffer, two condition variables block
 * producers when full and consumers when empty. */
typedef struct {
    QueuedJob jobs[EVENT_QUEUE_CAPACITY];
    int count;
    uint64_t next_seq;
    QueueOrder order;
    int closed;
    pthread_mutex_t lock;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
} EventQueue;

void event_queue_init(EventQueue *q, QueueOrder order);
void event_queue_destroy(EventQueue *q);
int event_queue_push(EventQueue *q, const QueuedJob *job);  /* 0 ok, -1 closed */
int event_queue_pop(EventQueue *q, QueuedJob *out);         /* 0 ok, -1 closed and empty */
void event_queue_close(EventQueue *q);

#endif
