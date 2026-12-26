// FEATURES: libc.pthread.pthread_cond_timedwait libc.pthread.pthread_cond_init libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// pthread_cond_timedwait with a deadline in the past and with a short future
// deadline both return ETIMEDOUT; the future one waits at least until its
// deadline.
// ORACLE: any
// TIMEOUT: 20
#include <errno.h>
#include <pthread.h>
#include <time.h>
#include "aux/p2t.h"

static pthread_mutex_t g_m;
static pthread_cond_t g_c;

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    struct timespec t0, t1, dl;

    /* a deadline already in the past: immediate ETIMEDOUT */
    if (pthread_mutex_lock(&g_m) != 0) { s->err = 1; return 0; }
    dl = p2t_deadline_ms(0);
    dl.tv_sec -= 1;
    if (pthread_cond_timedwait(&g_c, &g_m, &dl) != ETIMEDOUT)
        s->err = 2;
    pthread_mutex_unlock(&g_m);

    /* a short future deadline: ETIMEDOUT, and not before the deadline */
    if (pthread_mutex_lock(&g_m) != 0) { s->err = 3; return 0; }
    timespec_get(&t0, TIME_UTC);
    dl = p2t_deadline_ms(20);
    if (pthread_cond_timedwait(&g_c, &g_m, &dl) != ETIMEDOUT) {
        s->err = 4;
    } else {
        timespec_get(&t1, TIME_UTC);
        if (p2t_elapsed_ms(&t0, &t1) < 20)
            s->err = 5;                      /* returned before its deadline */
    }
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
    if (pthread_join(t, 0) != 0) return 4;
    if (s.err != 0) return 5 + s.err;
    return 0;
}
