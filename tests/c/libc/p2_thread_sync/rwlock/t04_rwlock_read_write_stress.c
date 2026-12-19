#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.pthread.pthread_rwlock_init libc.pthread.pthread_rwlock_rdlock libc.pthread.pthread_rwlock_wrlock libc.pthread.pthread_rwlock_unlock libc.pthread.pthread_create libc.pthread.pthread_join
// Readers and writers share one lock under load: the protected data (a
// counter and a checksum) stays consistent, and writers exclude readers.
// ORACLE: any
#include <pthread.h>

#define NREADERS 3
#define NWRITERS 2
#define ITERS 2000

static pthread_rwlock_t rw;
static pthread_mutex_t cnt_mu;                  /* makes the counters' RMW atomic */
static int writers_inside, readers_inside, violations, err;
static long data;

static void *reader(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERS; i++) {
        if (pthread_rwlock_rdlock(&rw) != 0) { err = 1; return 0; }
        pthread_mutex_lock(&cnt_mu);
        int w = writers_inside;
        if (w) violations++;
        readers_inside++;
        pthread_mutex_unlock(&cnt_mu);
        long snap = data;
        pthread_mutex_lock(&cnt_mu);
        readers_inside--;
        if (snap % 2 != 0) violations++;        /* writers always write even values */
        pthread_mutex_unlock(&cnt_mu);
        if (pthread_rwlock_unlock(&rw) != 0) { err = 2; return 0; }
    }
    return 0;
}

static void *writer(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERS; i++) {
        if (pthread_rwlock_wrlock(&rw) != 0) { err = 3; return 0; }
        pthread_mutex_lock(&cnt_mu);
        if (readers_inside) violations++;
        writers_inside++;
        pthread_mutex_unlock(&cnt_mu);
        data += 2;
        pthread_mutex_lock(&cnt_mu);
        writers_inside--;
        pthread_mutex_unlock(&cnt_mu);
        if (pthread_rwlock_unlock(&rw) != 0) { err = 4; return 0; }
    }
    return 0;
}

int main(void)
{
    pthread_t r[NREADERS], w[NWRITERS];
    pthread_mutex_init(&cnt_mu, 0);
    if (pthread_rwlock_init(&rw, 0) != 0) return 5;
    for (int i = 0; i < NWRITERS; i++)
        if (pthread_create(&w[i], 0, writer, 0) != 0) return 6;
    for (int i = 0; i < NREADERS; i++)
        if (pthread_create(&r[i], 0, reader, 0) != 0) return 7;
    for (int i = 0; i < NREADERS; i++)
        if (pthread_join(r[i], 0) != 0) return 8;
    for (int i = 0; i < NWRITERS; i++)
        if (pthread_join(w[i], 0) != 0) return 9;
    if (err) return err;
    if (violations) return 10;
    if (data != 2L * NWRITERS * ITERS) return 11;
    return 0;
}
