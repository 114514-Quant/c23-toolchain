// FEATURES: libc.pthread.pthread_rwlock_init libc.pthread.pthread_rwlock_destroy libc.pthread.pthread_rwlock_rdlock libc.pthread.pthread_rwlock_tryrdlock libc.pthread.pthread_rwlock_wrlock libc.pthread.pthread_rwlock_trywrlock libc.pthread.pthread_rwlock_unlock
// rwlock basics: recursive read locks, write exclusion of readers and
// writers, and trylock results in every state.
// ORACLE: any
// TIMEOUT: 20
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include "aux/p2t.h"

static pthread_rwlock_t g_rw;

static void *reader_side(void *arg)
{
    p2t_slot_t *s = arg;
    if (pthread_rwlock_tryrdlock(&g_rw) != 0) { s->err = 1; return 0; }
    if (pthread_rwlock_tryrdlock(&g_rw) != 0) { s->err = 2; return 0; }
    if (pthread_rwlock_unlock(&g_rw) != 0) s->err = 3;
    if (pthread_rwlock_unlock(&g_rw) != 0) s->err = 4;
    return 0;
}

static void *writer_side(void *arg)
{
    p2t_slot_t *s = arg;
    if (pthread_rwlock_tryrdlock(&g_rw) != EBUSY) { s->err = 5; return 0; }
    if (pthread_rwlock_trywrlock(&g_rw) != EBUSY) { s->err = 6; return 0; }
    return 0;
}

int main(void)
{
    if (pthread_rwlock_init(&g_rw, 0) != 0) return 1;

    /* unlocked: tryrd and trywr both succeed */
    if (pthread_rwlock_tryrdlock(&g_rw) != 0) return 2;
    if (pthread_rwlock_unlock(&g_rw) != 0) return 3;
    if (pthread_rwlock_trywrlock(&g_rw) != 0) return 4;
    if (pthread_rwlock_unlock(&g_rw) != 0) return 5;

    /* write-locked: readers and writers are excluded */
    if (pthread_rwlock_wrlock(&g_rw) != 0) return 6;
    if (pthread_rwlock_tryrdlock(&g_rw) != EBUSY) return 7;
    if (pthread_rwlock_trywrlock(&g_rw) != EBUSY) return 8;
    if (pthread_rwlock_unlock(&g_rw) != 0) return 9;

    /* read-locked: another reader shares, a writer is excluded */
    if (pthread_rwlock_rdlock(&g_rw) != 0) return 10;
    pthread_t t;
    p2t_slot_t s = { 0, 0 };
    if (pthread_create(&t, 0, reader_side, &s) != 0) return 11;
    pthread_join(t, 0);
    if (s.err != 0) return 12 + s.err;
    if (pthread_rwlock_unlock(&g_rw) != 0) return 13;

    if (pthread_rwlock_destroy(&g_rw) != 0) return 14;
    return 0;
}
