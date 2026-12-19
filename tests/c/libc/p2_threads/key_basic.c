// FEATURES: libc.pthread.pthread_key_create libc.pthread.pthread_key_delete libc.pthread.pthread_getspecific libc.pthread.pthread_setspecific
// Thread-specific data: values are per-thread, survive across calls, and a
// NULL slot reads back as NULL.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include "aux/p2t.h"

static pthread_key_t g_key;

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    if (pthread_getspecific(g_key) != 0) { s->err = 1; return 0; }
    if (pthread_setspecific(g_key, (void *)(intptr_t)(100 + s->idx)) != 0) {
        s->err = 2;
        return 0;
    }
    if (pthread_getspecific(g_key) != (void *)(intptr_t)(100 + s->idx)) {
        s->err = 3;
        return 0;
    }
    if (pthread_setspecific(g_key, (void *)(intptr_t)(200 + s->idx)) != 0) {
        s->err = 4;
        return 0;
    }
    if (pthread_getspecific(g_key) != (void *)(intptr_t)(200 + s->idx)) {
        s->err = 5;
        return 0;
    }
    return 0;
}

int main(void)
{
    pthread_t t[3];
    p2t_slot_t slots[3] = {0};

    if (pthread_key_create(&g_key, 0) != 0) return 1;
    if (pthread_getspecific(g_key) != 0) return 2;   /* main starts empty */
    if (pthread_setspecific(g_key, (void *)(intptr_t)7) != 0) return 3;
    if (pthread_getspecific(g_key) != (void *)(intptr_t)7) return 4;

    int rc = p2t_spawn(t, worker, slots, 3);
    if (rc == 0)
        rc = p2t_join(t, slots, 3);
    if (rc != 0) return rc;

    if (pthread_getspecific(g_key) != (void *)(intptr_t)7) return 5;
    if (pthread_key_delete(g_key) != 0) return 6;
    return 0;
}
