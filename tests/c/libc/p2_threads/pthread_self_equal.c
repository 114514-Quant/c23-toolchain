// FEATURES: libc.pthread.pthread_self libc.pthread.pthread_equal
// ORACLE: any
// pthread_self/pthread_equal: self is stable and equal to itself, differs
// from the main thread's id and from the other worker's id.
// TIMEOUT: 20
#include <pthread.h>
#include "aux/p2t.h"

static pthread_t g_main_id;

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t c;
    int filled[2];
    pthread_t id[2];
    int err[2];
} meet_t;

typedef struct { meet_t *mt; int me; } marg_t;

static void *worker(void *arg)
{
    marg_t *w = arg;
    meet_t *mt = w->mt;
    int me = w->me, other = 1 - me;

    pthread_t self = pthread_self();
    if (pthread_equal(self, self) == 0) { mt->err[me] = 1; return 0; }
    if (!pthread_equal(pthread_self(), self)) { mt->err[me] = 2; return 0; }
    if (pthread_equal(self, g_main_id) != 0) { mt->err[me] = 3; return 0; }

    pthread_t other_id;
    pthread_mutex_lock(&mt->m);
    mt->id[me] = self;
    mt->filled[me] = 1;
    pthread_cond_broadcast(&mt->c);
    while (!mt->filled[other])
        pthread_cond_wait(&mt->c, &mt->m);
    other_id = mt->id[other];
    pthread_mutex_unlock(&mt->m);

    if (pthread_equal(other_id, self) != 0) mt->err[me] = 4;
    return 0;
}

int main(void)
{
    g_main_id = pthread_self();
    if (pthread_equal(g_main_id, g_main_id) == 0)
        return 1;

    meet_t mt;
    if (pthread_mutex_init(&mt.m, 0) != 0) return 2;
    if (pthread_cond_init(&mt.c, 0) != 0) return 3;
    mt.filled[0] = mt.filled[1] = 0;
    mt.err[0] = mt.err[1] = 0;

    marg_t a = { &mt, 0 }, b = { &mt, 1 };
    pthread_t t0, t1;
    if (pthread_create(&t0, 0, worker, &a) != 0) return 800000;
    if (pthread_create(&t1, 0, worker, &b) != 0) return 800001;
    if (pthread_join(t0, 0) != 0) return 900000;
    if (pthread_join(t1, 0) != 0) return 900001;
    if (mt.err[0]) return 1000 + mt.err[0];
    if (mt.err[1]) return 2000 + mt.err[1];
    return 0;
}
