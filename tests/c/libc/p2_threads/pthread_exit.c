// FEATURES: libc.pthread.pthread_exit libc.pthread.pthread_join
// ORACLE: any
// TIMEOUT: 20
// pthread_exit from a worker and from a nested helper must deliver the exit
// value to pthread_join, exactly like a plain return.
#include <pthread.h>
#include "aux/p2t.h"

static void exit_with(int v)
{
    pthread_exit((void *)(intptr_t)v);
}

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    switch (s->idx) {
    case 0:
        exit_with(100);                     /* pthread_exit from a helper */
        break;
    case 1:
        pthread_exit((void *)(intptr_t)200);/* direct pthread_exit */
        break;
    default:
        return (void *)(intptr_t)300;       /* plain return */
    }
    return 0;
}

int main(void)
{
    pthread_t t[3];
    p2t_slot_t slots[3] = {0};

    int rc = p2t_spawn(t, worker, slots, 3);
    P2T_CHECK(rc == 0, rc);

    long want[3] = { 100, 200, 300 };
    for (int i = 0; i < 3; i++) {
        void *ret = 0;
        if (pthread_join(t[i], &ret) != 0)
            return 900000 + i;
        if ((intptr_t)ret != want[i])
            return 700000 + i;
    }
    return 0;
}
