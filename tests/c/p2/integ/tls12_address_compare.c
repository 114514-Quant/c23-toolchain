// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join lang.thread.tls lang.thread.tls-init lang.prog.threads
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls12 — integration: `&tls_var` is per-thread.  Each worker returns its
 * address; main compares them with its own and with each other.  On a correct
 * implementation all three addresses differ; with a shared static they are
 * equal.
 * gcc 13 / glibc: prints 1.
 */
#include <stdio.h>

typedef unsigned long pthread_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);

static _Thread_local int tls_var = 1;
static volatile int go;

static void *worker(void *arg)
{
    (void)arg;
    while (!go)
        ;
    return (void *)&tls_var;
}

int main(void)
{
    pthread_t t[2];
    void *a, *b;

    for (int k = 0; k < 2; k++)
        if (pthread_create(&t[k], 0, worker, 0) != 0)
            return 2;
    go = 1;
    if (pthread_join(t[0], &a) != 0 || pthread_join(t[1], &b) != 0)
        return 3;
    if (a == b)
        return 1;                       /* two threads shared one instance */
    if (a == (void *)&tls_var || b == (void *)&tls_var)
        return 4;                       /* a child used main's instance */
    tls_var = 7;
    if (tls_var != 7)
        return 5;
    printf("1\n");
    return 0;
}
