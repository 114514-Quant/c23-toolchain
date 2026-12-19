// FEATURES: libc.pthread.pthread_cond_init libc.pthread.pthread_cond_destroy libc.pthread.pthread_cond_wait libc.pthread.pthread_cond_signal libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// ORACLE: any
// TIMEOUT: 20
// cond_wait/signal handshake: a waiter blocked on the condition is woken by
// pthread_cond_signal after the flag it waits for was set under the mutex.
#include <pthread.h>
#include "aux/p2t.h"

static pthread_mutex_t g_m;
static pthread_cond_t g_c;
static int g_flag;

static void *waiter(void *arg)
{
    p2t_slot_t *s = arg;
    if (pthread_mutex_lock(&g_m) != 0) { s->err = 1; return 0; }
    while (!g_flag)
        if (pthread_cond_wait(&g_c, &g_m) != 0) { s->err = 2; break; }
    if (pthread_mutex_unlock(&g_m) != 0 && s->err == 0) s->err = 3;
    return 0;
}

int main(void)
{
    pthread_t t;
    p2t_slot_t s = { 0, 0 };

    if (pthread_mutex_init(&g_m, 0) != 0) return 1;
    if (pthread_cond_init(&g_c, 0) != 0) return 2;

    /* signalling with no waiter must be a harmless no-op */
    if (pthread_cond_signal(&g_c) != 0) return 3;
    if (pthread_cond_broadcast(&g_c) != 0) return 4;

    if (pthread_create(&t, 0, waiter, &s) != 0) return 5;
    if (pthread_mutex_lock(&g_m) != 0) return 6;
    g_flag = 1;
    if (pthread_mutex_unlock(&g_m) != 0) return 7;
    if (pthread_cond_signal(&g_c) != 0) return 8;
    if (pthread_join(t, 0) != 0) return 9;
    if (s.err != 0) return 10 + s.err;
    return 0;
}
