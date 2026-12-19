// FEATURES: libc.pthread.pthread_barrier_init libc.pthread.pthread_barrier_destroy libc.pthread.pthread_barrier_wait
// pthread_barrier_wait: N threads all receive PTHREAD_BARRIER_SERIAL_THREAD
// exactly once per round and the barrier is reusable.
// ORACLE: any
// TIMEOUT: 20
#define _GNU_SOURCE
#include <pthread.h>
#include "aux/p2t.h"

#define N 4
#define ROUNDS 25

static pthread_barrier_t g_bar;
static int g_serial[N];
static int g_round[N];

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    for (int r = 0; r < ROUNDS; r++) {
        int rc = pthread_barrier_wait(&g_bar);
        if (rc == PTHREAD_BARRIER_SERIAL_THREAD)
            g_serial[s->idx]++;
        else if (rc != 0)
            return 0;
        g_round[s->idx] = r + 1;
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};
    int serial_total = 0;

    if (pthread_barrier_init(&g_bar, 0, N) != 0) return 1;
    for (int i = 0; i < N; i++) {
        slots[i].idx = i;
        slots[i].err = 0;
    }
    for (int i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, worker, &slots[i]) != 0)
            return 2;
    for (int i = 0; i < N; i++)
        pthread_join(t[i], 0);
    for (int i = 0; i < N; i++) {
        if (g_round[i] != ROUNDS) return 3;
        serial_total += g_serial[i];
    }
    if (serial_total != ROUNDS) return 4;    /* one serial thread per round */
    pthread_barrier_destroy(&g_bar);
    return 0;
}
