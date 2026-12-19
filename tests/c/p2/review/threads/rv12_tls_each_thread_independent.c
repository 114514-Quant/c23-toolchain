// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// CFLAGS: -ftls-model=local-exec
/* rv12 — compiler (C23/Sema/Stmt.lean finishTU), concurrent angle on rv02:
 * an uninitialized file-scope _Thread_local counter must be private to each
 * thread.  With the tentative-definition bug the object is a shared .bss
 * static, so concurrent increments land on one variable and every thread
 * observes the global total instead of its own count.
 *
 * Each worker finishes its 1000 increments, waits until all workers finished
 * (per-worker flag array, no atomics needed), and only then reads its counter
 * and returns it — so the observed value is deterministic: 1000 per thread on
 * a correct implementation, ~4000 (shared total) on the buggy one.
 */
#include <stdio.h>

typedef unsigned long pthread_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);

static _Thread_local int counter;       /* uninitialized file-scope thread_local */
static volatile int done[4];
static volatile int go;

static void *worker(void *arg)
{
    long id = (long)arg;

    while (!go)
        ;
    for (int i = 0; i < 1000; i++)
        counter++;
    done[id] = 1;
    for (int i = 0; i < 4; i++)
        while (!done[i])
            ;
    return (void *)(long)counter;
}

int main(void)
{
    pthread_t t[4];
    void *res;

    for (long i = 0; i < 4; i++)
        if (pthread_create(&t[i], 0, worker, (void *)i) != 0)
            return 2;
    go = 1;
    for (int i = 0; i < 4; i++) {
        if (pthread_join(t[i], &res) != 0)
            return 3;
        if ((long)res != 1000) {
            printf("worker %d saw counter %ld, expected 1000 (TLS shared)\n",
                   i, (long)res);
            return 1;
        }
    }
    return 0;
}
