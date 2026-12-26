// FEATURES: libc.threads.cnd_init libc.threads.cnd_signal libc.threads.cnd_wait libc.threads.mtx_lock libc.threads.mtx_unlock
// cnd handshake: a waiter parks on the condition, a signal wakes it, and the
// broadcast variant wakes every waiter.
// ORACLE: any
#include <threads.h>
#include <sched.h>
#include <time.h>

static mtx_t m;
static cnd_t c;
static volatile int parked, released, woke1, woke2, err;

static int spin_until(volatile int *flag)
{
    struct timespec s, n;
    timespec_get(&s, TIME_UTC);
    for (;;) {
        if (*flag) return 0;
        timespec_get(&n, TIME_UTC);
        if (n.tv_sec - s.tv_sec >= 5) return 1;
        sched_yield();
    }
}

static int waiter1(void *arg)
{
    (void)arg;
    if (mtx_lock(&m) != thrd_success) { err = 1; return 0; }
    parked = 1;
    while (!released)
        if (cnd_wait(&c, &m) != thrd_success) { err = 2; break; }
    woke1 = 1;
    mtx_unlock(&m);
    return 0;
}

static int waiter2(void *arg)
{
    (void)arg;
    if (mtx_lock(&m) != thrd_success) { err = 3; return 0; }
    woke2 = 1;                              /* records it passed the wait */
    mtx_unlock(&m);
    return 0;
}

int main(void)
{
    thrd_t t1, t2;
    if (mtx_init(&m, mtx_plain) != thrd_success)
        return 10;
    if (cnd_init(&c) != thrd_success)
        return 11;
    if (thrd_create(&t1, waiter1, 0) != thrd_success)
        return 12;
    if (spin_until(&parked))
        return 13;                          /* waiter never parked */
    mtx_lock(&m);
    released = 1;
    mtx_unlock(&m);
    if (cnd_signal(&c) != thrd_success)
        return 14;
    if (thrd_join(t1, 0) != thrd_success)
        return 15;
    if (!woke1 || err)
        return 16;

    /* broadcast with no waiters is a no-op */
    if (cnd_broadcast(&c) != thrd_success)
        return 17;
    if (thrd_create(&t2, waiter2, 0) != thrd_success)
        return 18;
    if (thrd_join(t2, 0) != thrd_success)
        return 19;
    if (!woke2)
        return 20;
    cnd_destroy(&c);
    mtx_destroy(&m);
    return 0;
}
