// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join lang.thread.tls lang.thread.tls-init lang.prog.threads
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls13 — integration: mixed alignments (1 and 64) in a threaded program.
 * Each worker checks its own copies: the align-64 array keeps its initialiser,
 * the align-1 chars keep theirs, and the array address stays 64-aligned.
 * gcc 13 / glibc: prints 1.
 */
#include <stdio.h>

typedef unsigned long pthread_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);

static _Thread_local _Alignas(64) char big[16] = "init";
static _Thread_local char c1 = 'a';
static _Thread_local char c2;
static volatile int go;

static void *worker(void *arg)
{
    long id = (long)arg;
    while (!go)
        ;
    c1 = (char)('a' + id);
    c2 = (char)id;
    if (big[0] != 'i' || big[3] != 't')
        return (void *)1L;
    if (((unsigned long)big % 64) != 0)
        return (void *)2L;
    if (c1 != (char)('a' + id) || c2 != (char)id)
        return (void *)3L;
    return 0;
}

int main(void)
{
    pthread_t t[3];
    void *res;

    for (long k = 0; k < 3; k++)
        if (pthread_create(&t[k], 0, worker, (void *)k) != 0)
            return 2;
    go = 1;
    for (long k = 0; k < 3; k++) {
        if (pthread_join(t[k], &res) != 0)
            return 3;
        if (res != 0) {
            printf("worker %ld failed check %ld\n", k, (long)res);
            return 1;
        }
    }
    if (c1 != 'a' || c2 != 0 || big[0] != 'i')
        return 3;                       /* children corrupted main's copies */
    printf("1\n");
    return 0;
}
