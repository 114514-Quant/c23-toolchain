// FEATURES: libc.pthread.pthread_mutex_trylock libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// trylock stress: workers grab the mutex with trylock whenever it is free;
// the counter equals the total number of successful trylocks.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include "aux/p2t.h"

#define N 4
#define LOOPS 20000

static pthread_mutex_t g_m;
static long g_cnt;
static long g_won[N];

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    long won = 0;
    for (int k = 0; k < LOOPS; k++) {
        if (pthread_mutex_trylock(&g_m) == 0) {
            g_cnt++;
            won++;
            pthread_mutex_unlock(&g_m);
        }
    }
    g_won[s->idx] = won;
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    if (pthread_mutex_init(&g_m, 0) != 0) return 1;
    int rc = p2t_spawn(t, worker, slots, N);
    if (rc == 0)
        rc = p2t_join(t, slots, N);
    if (rc != 0) return rc;

    long sum = 0;
    for (int i = 0; i < N; i++)
        sum += g_won[i];
    if (sum != g_cnt) return 2;
    return 0;
}
