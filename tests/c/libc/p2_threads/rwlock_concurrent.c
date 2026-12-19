// FEATURES: libc.pthread.pthread_rwlock_rdlock libc.pthread.pthread_rwlock_unlock libc.pthread.pthread_rwlock_wrlock libc.pthread.pthread_rwlock_trywrlock
// Concurrent readers plus one writer: readers hold the read lock while
// checking a snapshot, the writer flips the data under the write lock, and
// every read observation is a consistent snapshot.
// ORACLE: any
// TIMEOUT: 20
#define _GNU_SOURCE
#include <pthread.h>
#include "aux/p2t.h"

#define NREADERS 3
#define WRITES 300

static pthread_rwlock_t g_rw;
static long g_data;
static int g_err;

static void *writer(void *arg)
{
    (void)arg;
    for (int i = 1; i <= WRITES; i++) {
        if (pthread_rwlock_wrlock(&g_rw) != 0) { g_err = 1; return 0; }
        g_data = i;
        if (pthread_rwlock_unlock(&g_rw) != 0) { g_err = 2; return 0; }
    }
    return 0;
}

static void *reader(void *arg)
{
    p2t_slot_t *s = arg;
    for (int k = 0; k < 4000; k++) {
        if (pthread_rwlock_rdlock(&g_rw) != 0) { s->err = 1; return 0; }
        long v = g_data;                     /* snapshot under the read lock */
        if (v < 0 || v > WRITES)
            s->err = 2;                      /* torn or impossible value */
        if (pthread_rwlock_unlock(&g_rw) != 0) { s->err = 3; return 0; }
    }
    return 0;
}

int main(void)
{
    pthread_t w, r[NREADERS];
    p2t_slot_t slots[NREADERS] = {0};

    if (pthread_rwlock_init(&g_rw, 0) != 0) return 1;
    if (pthread_create(&w, 0, writer, 0) != 0) return 2;
    for (int i = 0; i < NREADERS; i++)
        if (pthread_create(&r[i], 0, reader, &slots[i]) != 0)
            return 3;
    if (pthread_join(w, 0) != 0) return 4;
    for (int i = 0; i < NREADERS; i++)
        if (pthread_join(r[i], 0) != 0) return 5;
    if (g_err != 0) return 6;
    for (int i = 0; i < NREADERS; i++)
        if (slots[i].err != 0) return 7 + slots[i].err;
    if (g_data != WRITES) return 8;
    return 0;
}
