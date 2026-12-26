// FEATURES: lang.decl.alignas lang.std.c23-mode libc.pthread.pthread_create libc.pthread.pthread_join
// CFLAGS: -ftls-model=local-exec
// ORACLE: any
// C23 6.7.5 + 6.7.2.4: `_Alignas(64)` and `_Thread_local` on the same tentative
// definition: the end-of-TU storage must be thread-local AND keep the requested
// 64-byte alignment; each thread also needs its own copy.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>

static volatile int child_done, main_ack;

_Alignas(64) static _Thread_local char buf[16];   /* tentative definition */

static void *child(void *arg)
{
    (void)arg;
    if ((uintptr_t)buf % 64 != 0) {
        printf("child: thread-local tentative not 64-byte aligned (%p)\n", (void *)buf);
        exit(1);
    }
    buf[0] = 42;                        /* must not be visible in main */
    child_done = 1;
    while (!main_ack)
        ;
    return 0;
}

int main(void)
{
    if ((uintptr_t)buf % 64 != 0) {
        printf("main: thread-local tentative not 64-byte aligned (%p)\n", (void *)buf);
        return 1;
    }
    pthread_t t;
    if (pthread_create(&t, 0, child, 0) != 0)
        return 2;
    while (!child_done)
        ;
    if (buf[0] != 0) {
        printf("main saw child's write (%d): TLS not per-thread\n", buf[0]);
        return 1;
    }
    main_ack = 1;
    pthread_join(t, 0);
    return 0;
}
