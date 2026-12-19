// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// CFLAGS: -ftls-model=local-exec
/* rv03 — DEFECT (c23cc: SIGSEGV; glibc/gcc: passes): a block-scope
 * `static _Thread_local` object accessed inside a child thread crashes the
 * process. The object is deliberately *uninitialized* so the test does not
 * depend on the .tdata image copy that pthread_create is missing (rv01) —
 * this isolates the child-side TLS placement path: the compiler emits the
 * object into .tbss (PT_TLS p_filesz==0, p_memsz==4) and addresses it as
 * [fs: tpoff] with a negative offset, i.e. storage below the thread pointer.
 * On c23cc the child faults (SIGSEGV, si_addr == child stack_top-4) as soon
 * as the worker touches `c`, before pthread_exit makes any syscall — the
 * child's TLS block / thread-pointer layout does not cover the .tbss part
 * the way the main thread's startup block does.
 *
 * C23 6.7.2.4p2/p4: every thread_local object has distinct per-thread
 * storage, zero-initialized if no initializer. glibc/gcc 13 run this file
 * to completion with exit status 0 and no output.
 */
#include <stdio.h>

typedef unsigned long pthread_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);

static void *worker(void *arg)
{
    static _Thread_local int c;         /* uninitialized block-scope thread_local */
    long id = (long)arg;

    if (c != 0)
        return (void *)1;               /* not zero-initialized */
    c = (int)id;
    for (int i = 0; i < 3; i++)
        c++;
    if (c != (int)id + 3)
        return (void *)2;               /* storage shared with another thread */
    return 0;
}

int main(void)
{
    pthread_t t[3];
    void *res;

    for (long i = 0; i < 3; i++)
        if (pthread_create(&t[i], 0, worker, (void *)(i + 1)) != 0)
            return 2;
    for (int i = 0; i < 3; i++) {
        if (pthread_join(t[i], &res) != 0)
            return 3;
        if (res != 0) {
            printf("worker %d failed with code %ld\n", i, (long)res);
            return 1;
        }
    }
    return 0;
}
