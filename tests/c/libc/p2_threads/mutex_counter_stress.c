// FEATURES: libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// Race stress with a fixed iteration count: 4 workers increment one shared
// counter under a mutex; the final value must be exact.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include "aux/p2t.h"

#define N 4
#define LOOPS 25000

static pthread_mutex_t g_m;
static long g_cnt;

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    for (int k = 0; k < LOOPS; k++) {
        if (pthread_mutex_lock(&g_m) != 0) { s->err = 1; return 0; }
        g_cnt++;
        if (pthread_mutex_unlock(&g_m) != 0) { s->err = 2; return 0; }
    }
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
    if (g_cnt != (long)N * LOOPS) return 2;
    return 0;
}
