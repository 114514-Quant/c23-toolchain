// FEATURES: lang.decl.alignas lang.std.c23-mode libc.pthread.pthread_create libc.pthread.pthread_join
// MODE: run
// CFLAGS: -ftls-model=local-exec
// ORACLE: any
// C23 6.7.2.4 / 6.9.2: a file-scope `_Thread_local` object declared without an
// initializer (a tentative definition) must still get thread-local storage:
// `finishTU` provides the storage at the end of the translation unit and has to
// carry the `threadLocal` flag through, or the object silently lands in `.bss`
// and every thread shares one copy.  Each worker increments its own copy 1000
// times and reports the result; the copies must not interfere.
#include <pthread.h>
#include <stdio.h>

static _Thread_local int counter[16];   /* tentative: no initializer anywhere */

static void *worker(void *arg)
{
    (void)arg;
    for (int i = 0; i < 1000; i++)
        counter[0]++;
    return (void *)(long)counter[0];    /* 1000 iff counter is per-thread */
}

int main(void)
{
    pthread_t t[3];
    for (long i = 0; i < 3; i++)
        if (pthread_create(&t[i], 0, worker, (void *)(long)i) != 0)
            return 2;
    long total = 0;
    for (int i = 0; i < 3; i++) {
        void *retval = 0;
        if (pthread_join(t[i], &retval) != 0)
            return 3;
        total += (long)retval;
    }
    if (total != 3000) {
        printf("per-thread counts summed to %ld, expected 3000 (TLS shared)\n", total);
        return 1;
    }
    return 0;
}
