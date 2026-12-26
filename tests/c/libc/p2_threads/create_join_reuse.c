/* Create/join address-reuse stress: 8 creator threads each run 300
 * pthread_create/pthread_join cycles (joinable children return a distinct
 * value) and also create one detached child per 10 cycles.  Thread stacks
 * are recycled constantly, so a joiner released before the kernel's
 * CLONE_CHILD_CLEARTID store, or a detached thread whose cleartid store
 * lands after its munmap, corrupts a newer thread's TCB (wrong join value,
 * early unmap of a live stack).  Regression test for FIX-P2-MAN52. */
// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join libc.pthread.pthread_detach
// ORACLE: any
// TIMEOUT: 60
#define _GNU_SOURCE
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

#define CREATORS 8
#define CYCLES 300

static atomic_int g_bad;
static atomic_int g_detached_done;

static void *child(void *arg)
{
    return arg;
}

static void *detached_child(void *arg)
{
    (void)arg;
    atomic_fetch_add(&g_detached_done, 1);
    return 0;
}

static void *creator(void *arg)
{
    long base = (long)arg * 100000;
    for (long i = 1; i <= CYCLES; i++) {
        pthread_t t;
        void *res = 0;
        if (pthread_create(&t, 0, child, (void *)(base + i)) != 0) {
            atomic_store(&g_bad, 1);
            break;
        }
        if (pthread_join(t, &res) != 0 || res != (void *)(base + i))
            atomic_store(&g_bad, 1);
        if (i % 10 == 0) {
            pthread_attr_t a;
            pthread_attr_init(&a);
            pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
            if (pthread_create(&t, &a, detached_child, 0) != 0)
                atomic_store(&g_bad, 1);
            pthread_attr_destroy(&a);
        }
    }
    return 0;
}

int main(void)
{
    pthread_t c[CREATORS];
    for (long k = 0; k < CREATORS; k++)
        if (pthread_create(&c[k], 0, creator, (void *)(k + 1)) != 0)
            return 2;
    for (int k = 0; k < CREATORS; k++)
        if (pthread_join(c[k], 0) != 0)
            return 3;
    printf("bad=%d\n", atomic_load(&g_bad));
    return 0;
}
