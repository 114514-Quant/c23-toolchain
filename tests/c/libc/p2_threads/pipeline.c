// FEATURES: libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_cond_wait libc.pthread.pthread_cond_signal libc.pthread.pthread_cond_broadcast libc.pthread.pthread_mutex_init libc.pthread.pthread_cond_init
// Three-stage pipeline: stage threads pass items through queues guarded by
// mutex/cond; every item arrives exactly once, in order per queue.
// ORACLE: total consumed == items produced.
#include <pthread.h>
#include "aux/p2t.h"

#define ITEMS 200

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t c;
    int buf[ITEMS];
    int head, tail;      /* tail: write pos, head: read pos */
    int closed;
} queue_t;

static queue_t g_q1, g_q2;
static long g_stage1, g_stage2;

static void q_init(queue_t *q)
{
    pthread_mutex_init(&q->m, 0);
    pthread_cond_init(&q->c, 0);
    q->head = q->tail = q->closed = 0;
}

static void q_put(queue_t *q, int v)
{
    pthread_mutex_lock(&q->m);
    q->buf[q->tail % ITEMS] = v;
    q->tail++;
    pthread_cond_signal(&q->c);
    pthread_mutex_unlock(&q->m);
}

/* returns -1 when the queue is closed and drained */
static int q_get(queue_t *q)
{
    pthread_mutex_lock(&q->m);
    while (q->head == q->tail && !q->closed)
        pthread_cond_wait(&q->c, &q->m);
    int v = -1;
    if (q->head != q->tail) {
        v = q->buf[q->head % ITEMS];
        q->head++;
    }
    pthread_mutex_unlock(&q->m);
    return v;
}

static void q_close(queue_t *q)
{
    pthread_mutex_lock(&q->m);
    q->closed = 1;
    pthread_cond_broadcast(&q->c);
    pthread_mutex_unlock(&q->m);
}

static void *stage1(void *arg)
{
    p2t_slot_t *s = arg;
    int v;
    while ((v = q_get(&g_q1)) >= 0) {
        g_stage1++;
        q_put(&g_q2, v + 1000);
    }
    q_close(&g_q2);
    return 0;
}

static void *stage2(void *arg)
{
    p2t_slot_t *s = arg;
    int v;
    while ((v = q_get(&g_q2)) >= 0)
        g_stage2++;
    return 0;
}

int main(void)
{
    pthread_t t1, t2;
    p2t_slot_t s1 = { 0, 0 }, s2 = { 0, 0 };

    q_init(&g_q1);
    q_init(&g_q2);
    pthread_create(&t2, 0, stage2, &s2);
    pthread_create(&t1, 0, stage1, &s1);
    for (int i = 0; i < ITEMS; i++)
        q_put(&g_q1, i);
    q_close(&g_q1);
    pthread_join(t1, 0);
    pthread_join(t2, 0);
    if (s1.err || s2.err) return 5;
    if (g_stage1 != ITEMS || g_stage2 != ITEMS) return 6;
    return 0;
}
