// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
/* rv02 — compiler: a file-scope _Thread_local object is silently emitted as a
 * plain global unless -ftls-model=local-exec is passed explicitly.
 *
 * c23cc's default TLS model produces no TLS code at all: `static _Thread_local
 * int x;` compiles to an ordinary .bss static addressed via %rip, with no
 * diagnostic.  All threads then share one copy of every thread_local object.
 * (With -ftls-model=local-exec the initialized case works — see rv01/rv12.)
 *
 * glibc/gcc behavior: each thread has its own zero-initialized copy; the child
 * writing 100 never becomes visible in main.
 * Reproduction: fails on c23cc (main observes the child's 100), passes on glibc.
 */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned long pthread_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);

static _Thread_local int tvar;          /* uninitialized file-scope thread_local */
static volatile int child_set, main_ack;

static void *child(void *arg)
{
    (void)arg;
    tvar = 100;
    child_set = 1;
    while (!main_ack)
        ;                               /* keep the child alive while main checks */
    return 0;
}

int main(void)
{
    pthread_t t;
    void *res = 0;

    if (pthread_create(&t, 0, child, 0) != 0)
        return 2;
    while (!child_set)
        ;
    if (tvar != 0) {
        printf("main saw child's _Thread_local write (%d): TLS not per-thread\n", tvar);
        return 1;
    }
    main_ack = 1;
    if (pthread_join(t, &res) != 0)
        return 3;
    return 0;
}
