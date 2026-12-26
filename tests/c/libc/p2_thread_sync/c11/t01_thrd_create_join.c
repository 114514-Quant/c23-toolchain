// FEATURES: libc.threads.thrd_create libc.threads.thrd_join libc.threads.thrd_current libc.threads.thrd_equal libc.threads.thrd_yield
// thrd_create/thrd_join round trip: the start routine runs, its return value
// reaches the joiner, and thrd_current/thrd_equal identify threads.
// ORACLE: any
#include <threads.h>

static volatile int ran;
static int worker(void *arg)
{
    long *p = arg;
    ran = 1;
    return (int)(52 + *p);
}

static int yielder(void *arg)
{
    (void)arg;
    thrd_yield();
    return 7;
}

int main(void)
{
    long three = 3;
    thrd_t t, u;
    int res = -1;

    if (thrd_create(&t, worker, &three) != thrd_success)
        return 1;
    if (thrd_join(t, &res) != thrd_success)
        return 2;
    if (!ran)
        return 3;
    if (res != 55)
        return 4;

    if (thrd_create(&u, yielder, 0) != thrd_success)
        return 5;
    if (thrd_join(u, &res) != thrd_success || res != 7)
        return 6;

    thrd_t self = thrd_current();
    if (!thrd_equal(self, self))
        return 7;
    if (thrd_equal(self, t))
        return 8;                           /* main vs a worker thread */
    return 0;
}
