// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// CFLAGS: -ftls-model=local-exec
/* rv01 — PH2-PTHREAD-CORE: pthread_create does not copy the TLS initialization
 * image (.tdata) into the new thread's TLS block.
 *
 * The process startup path (libc/src/process/start.c) memcpy's __c23_tls_image
 * for the main thread only.  pthread_create (libc/src/thread/core/pthread_create.c)
 * maps [stack][TLS block][TCB] but never copies the .tdata image, so every
 * initialized _Thread_local object reads as 0 in created threads.
 *
 * glibc/gcc behavior: a created thread sees the .tdata initializer (42 here).
 * Reproduction: fails on c23cc (child sees 0), passes on glibc.
 */
#include <stdio.h>
#include <stdlib.h>

typedef unsigned long pthread_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);

static _Thread_local int tdata_var = 42;
static int child_saw;

static void *child(void *arg)
{
    (void)arg;
    child_saw = tdata_var;
    return 0;
}

int main(void)
{
    pthread_t t;
    void *res = 0;

    if (pthread_create(&t, 0, child, 0) != 0)
        return 2;
    if (pthread_join(t, &res) != 0)
        return 3;
    if (child_saw != 42) {
        printf("child saw initialized _Thread_local == %d, expected 42\n", child_saw);
        return 1;
    }
    return 0;
}
