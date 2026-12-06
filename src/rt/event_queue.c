#include "event_queue.h"

void event_queue_init(EventQueue *q, QueueOrder order)
{
    q->count = 0;
    q->next_seq = 0;
    q->order = order;
    q->closed = 0;
    pthread_mutex_init(&q->lock, NULL);
    pthread_cond_init(&q->not_empty, NULL);
    pthread_cond_init(&q->not_full, NULL);
}

void event_queue_destroy(EventQueue *q)
{
    pthread_mutex_destroy(&q->lock);
    pthread_cond_destroy(&q->not_empty);
    pthread_cond_destroy(&q->not_full);
}

int event_queue_push(EventQueue *q, const QueuedJob *job)
{
    pthread_mutex_lock(&q->lock);
    while (q->count == EVENT_QUEUE_CAPACITY && !q->closed)
        pthread_cond_wait(&q->not_full, &q->lock);
    if (q->closed) { pthread_mutex_unlock(&q->lock); return -1; }
    q->jobs[q->count] = *job;
    q->jobs[q->count].seq = q->next_seq++;
    q->count++;
    pthread_cond_signal(&q->not_empty);
    pthread_mutex_unlock(&q->lock);
    return 0;
}

static int pick(const EventQueue *q)
{
    int i, best = 0;
    if (q->order == QUEUE_FIFO) {
        for (i = 1; i < q->count; i++)
            if (q->jobs[i].seq < q->jobs[best].seq) best = i;
        return best;
    }
    for (i = 1; i < q->count; i++) {
        const QueuedJob *a = &q->jobs[i], *b = &q->jobs[best];
        if (a->priority > b->priority ||
            (a->priority == b->priority && a->seq < b->seq))
            best = i;
    }
    return best;
}

int event_queue_pop(EventQueue *q, QueuedJob *out)
{
    int i;
    pthread_mutex_lock(&q->lock);
    while (q->count == 0 && !q->closed)
        pthread_cond_wait(&q->not_empty, &q->lock);
    if (q->count == 0) { pthread_mutex_unlock(&q->lock); return -1; }
    i = pick(q);
    *out = q->jobs[i];
    q->jobs[i] = q->jobs[q->count - 1];
    q->count--;
    pthread_cond_signal(&q->not_full);
    pthread_mutex_unlock(&q->lock);
    return 0;
}

void event_queue_close(EventQueue *q)
{
    pthread_mutex_lock(&q->lock);
    q->closed = 1;
    pthread_cond_broadcast(&q->not_empty);
    pthread_cond_broadcast(&q->not_full);
    pthread_mutex_unlock(&q->lock);
}
