// FEATURES: libc.pthread.pthread_cond_signal libc.pthread.pthread_cond_broadcast libc.pthread.pthread_cond_wait libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// ORACLE: any
// Producer/consumer over a shared counter: consumers wait on the condition
// until the producer has produced all items and set the done flag.
// TIMEOUT: 20
#include <pthread.h>
#include <sched.h>
#include "aux/p2t.h"

#define ITEMS 1000
#define NCONSUMERS 2

static pthread_mutex_t g_m;
static pthread_cond_t g_c;
static long g_count;
static int g_done;
static long g_consumed[NCONSUMERS];

static void *producer(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITEMS; i++) {
        pthread_mutex_lock(&g_m);
        g_count++;
        pthread_mutex_unlock(&g_m);
        pthread_cond_signal(&g_c);
    }
    pthread_mutex_lock(&g_m);
    g_done = 1;
    pthread_mutex_unlock(&g_m);
    pthread_cond_broadcast(&g_c);
    return 0;
}

static void *consumer(void *arg)
{
    p2t_slot_t *s = arg;
    long got = 0;
    for (;;) {
        pthread_mutex_lock(&g_m);
        while (g_count == 0 && !g_done)
            if (pthread_cond_wait(&g_c, &g_m) != 0) { s->err = 1; break; }
        if (g_count > 0) {
            g_count--;
            got++;
        } else if (g_done) {
            pthread_mutex_unlock(&g_m);
            break;
        }
        pthread_mutex_unlock(&g_m);
    }
    g_consumed[s->idx] = got;
    return 0;
}

int main(void)
{
    pthread_t tp, tc[NCONSUMERS];
    p2t_slot_t slots[NCONSUMERS] = {0};
    long total = 0;

    if (pthread_mutex_init(&g_m, 0) != 0) return 1;
    if (pthread_cond_init(&g_c, 0) != 0) return 2;
    if (pthread_create(&tp, 0, producer, 0) != 0) return 3;
    for (int i = 0; i < NCONSUMERS; i++) {
        slots[i].idx = i;
        slots[i].err = 0;
    }
    for (int i = 0; i < NCONSUMERS; i++)
        if (pthread_create(&tc[i], 0, consumer, &slots[i]) != 0)
            return 4;
    if (pthread_join(tp, 0) != 0) return 5;
    for (int i = 0; i < NCONSUMERS; i++)
        if (pthread_join(tc[i], 0) != 0) return 6;
    for (int i = 0; i < NCONSUMERS; i++) {
        if (slots[i].err != 0) return 7 + i;
        total += g_consumed[i];
    }
    if (total != ITEMS) return 8;
    return 0;
}
