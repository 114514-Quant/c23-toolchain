// FEATURES: libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_getspecific libc.pthread.pthread_setspecific libc.pthread.pthread_key_create libc.pthread.pthread_key_delete libc.pthread.pthread_self
// Library reentrancy: errno is per-thread, malloc/free runs concurrently,
// and TSD slots stay thread-local while other threads churn theirs.
// ORACLE: any
// TIMEOUT: 20
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include "aux/p2t.h"

#define N 4
#define LOOPS 500

static pthread_key_t g_key;

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;

    /* errno is per-thread: set it here, check it is not clobbered */
    errno = 0;
    for (int k = 0; k < 500; k++) {
        void *p = malloc(64 + (k % 32));
        if (!p) { s->err = 1; return 0; }
        memset(p, 0x5a, 64 + (k % 32));
        free(p);
        if (errno != 0) { s->err = 2; return 0; }
    }

    /* TSD stays ours while everyone writes theirs */
    if (pthread_setspecific(g_key, (void *)(intptr_t)(900 + s->idx))) {
        s->err = 3;
        return 0;
    }
    if (pthread_getspecific(g_key) != (void *)(intptr_t)(900 + s->idx)) {
        s->err = 4;
        return 0;
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    if (pthread_key_create(&g_key, 0) != 0) return 1;
    int rc = p2t_spawn(t, worker, slots, N);
    if (rc == 0)
        rc = p2t_join(t, slots, N);
    if (rc != 0) return rc;
    if (pthread_key_delete(g_key) != 0) return 2;
    return 0;
}
