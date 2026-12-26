// FEATURES: libc.pthread.pthread_cond_timedwait libc.pthread.pthread_cond_signal libc.pthread.pthread_cond_wait libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// pthread_cond_timedwait woken by a signal returns 0 and observes the flag
// that was set under the mutex before the signal.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <sched.h>
#include <time.h>
#include "aux/p2t.h"

static pthread_mutex_t g_m;
static pthread_cond_t g_c;
static int g_parked, g_flag;

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    struct timespec dl = p2t_deadline_ms(10000);
    int rc;

    if (pthread_mutex_lock(&g_m) != 0) { s->err = 1; return 0; }
    g_parked = 1;
    while (!g_flag) {
        rc = pthread_cond_timedwait(&g_c, &g_m, &dl);
        if (rc != 0) { s->err = 2; break; }   /* timed out: never signalled */
    }
    if (s->err == 0 && !g_flag)
        s->err = 3;
    pthread_mutex_unlock(&g_m);
    return 0;
}

int main(void)
{
    pthread_t t;
    p2t_slot_t s = { 0, 0 };

    if (pthread_mutex_init(&g_m, 0) != 0) return 1;
    if (pthread_cond_init(&g_c, 0) != 0) return 2;
    if (pthread_create(&t, 0, worker, &s) != 0) return 3;
    for (;;) {
        int ready;
        pthread_mutex_lock(&g_m);
        ready = g_parked;
        pthread_mutex_unlock(&g_m);
        if (ready) break;
        sched_yield();
    }
    pthread_mutex_lock(&g_m);
    g_flag = 1;
    pthread_mutex_unlock(&g_m);
    pthread_cond_signal(&g_c);
    pthread_join(t, 0);
    if (s.err != 0) return 4 + s.err;
    return 0;
}
