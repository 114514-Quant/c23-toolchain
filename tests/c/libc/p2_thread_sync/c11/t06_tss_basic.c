// FEATURES: libc.threads.tss_create libc.threads.tss_set libc.threads.tss_get libc.threads.tss_delete libc.threads.thrd_create libc.threads.thrd_join
// Thread-specific storage: each thread sees its own value, the main thread
// never sees a worker's value, and tss_delete frees the key.
// ORACLE: any
#include <pthread.h>
#include <threads.h>

static tss_t key;
static volatile int err;

static int worker(void *arg)
{
    long me = (long)arg;
    if (tss_get(key) != 0)
        err = 1;                            /* starts out null */
    if (tss_set(key, (void *)(me * 10 + 1)) != thrd_success)
        err = 2;
    if ((long)tss_get(key) != me * 10 + 1)
        err = 3;
    return 0;
}

int main(void)
{
    thrd_t t[2];

    if (tss_create(&key, 0) != thrd_success)
        return 1;
    if (tss_get(key) != 0)
        err = 4;
    for (long i = 0; i < 2; i++)
        if (thrd_create(&t[i], worker, (void *)i) != thrd_success)
            return 2;
    for (int i = 0; i < 2; i++)
        if (thrd_join(t[i], 0) != thrd_success)
            return 3;
    if (err)
        return 4 + err;
    if (tss_get(key) != 0)
        return 8;                           /* main's value untouched */
    tss_delete(key);
    return 0;
}
