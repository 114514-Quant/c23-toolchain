// FEATURES: libc.threads.call_once libc.threads.ONCE_FLAG_INIT libc.threads.thrd_create libc.threads.thrd_join
// call_once runs its function exactly once even when four threads race
// through it; the once flag starts from ONCE_FLAG_INIT.
// ORACLE: any
#include <threads.h>

#define NTHREADS 4

static once_flag flag = ONCE_FLAG_INIT;
static volatile int count;
static volatile int wrong_thread;

static void init(void)
{
    count++;
}

static int racer(void *arg)
{
    (void)arg;
    call_once(&flag, init);
    return 0;
}

int main(void)
{
    thrd_t t[NTHREADS];
    for (int i = 0; i < NTHREADS; i++)
        if (thrd_create(&t[i], racer, 0) != thrd_success)
            return 1;
    call_once(&flag, init);
    for (int i = 0; i < NTHREADS; i++)
        if (thrd_join(t[i], 0) != thrd_success)
            return 2;
    if (count != 1)
        return 3;                           /* init ran exactly once */
    return 0;
}
