// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// pthread_create/pthread_join: 8 workers run per-thread work and return a
// value that pthread_join must hand back unchanged.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include "aux/p2t.h"

#define N 8

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    long acc = 0;
    for (int i = 0; i < 1000; i++)
        acc += i % 7;                       /* 2997 for i in [0,1000) */
    if (acc != 2997)
        s->err = 1;
    return (void *)(intptr_t)(s->idx * 3 + 7);
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    int rc = p2t_spawn(t, worker, slots, N);
    P2T_CHECK(rc == 0, rc);

    for (int i = 0; i < N; i++) {
        void *ret = 0;
        if (pthread_join(t[i], &ret) != 0)
            return 900000 + i;
        if (slots[i].err != 0)
            return P2T_ENC(i, slots[i].err);
        if ((intptr_t)ret != (intptr_t)(i * 3 + 7))
            return 700000 + i;
    }
    return 0;
}
