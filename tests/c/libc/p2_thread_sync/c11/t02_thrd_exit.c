// FEATURES: libc.threads.thrd_exit libc.threads.thrd_join libc.threads.thrd_create
// thrd_exit from the start routine ends the thread with the given result,
// which thrd_join observes; a thread may also exit from a helper called by
// the start routine.
// ORACLE: any
#include <threads.h>

static int deep_exit(void *arg)
{
    (void)arg;
    thrd_exit(42);
    return 99;                              /* never reached */
}

static volatile int flag;
static int waiter_then_exit(void *arg)
{
    (void)arg;
    while (!flag)
        thrd_yield();
    thrd_exit(5);
}

int main(void)
{
    thrd_t t;
    int res = -1;

    if (thrd_create(&t, deep_exit, 0) != thrd_success)
        return 1;
    if (thrd_join(t, &res) != thrd_success)
        return 2;
    if (res != 42)
        return 3;

    if (thrd_create(&t, waiter_then_exit, 0) != thrd_success)
        return 4;
    flag = 1;
    if (thrd_join(t, &res) != thrd_success)
        return 5;
    if (res != 5)
        return 6;
    return 0;
}
