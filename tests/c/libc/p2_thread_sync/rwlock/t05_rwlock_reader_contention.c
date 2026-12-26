#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.pthread.pthread_rwlock_init libc.pthread.pthread_rwlock_rdlock libc.pthread.pthread_rwlock_tryrdlock libc.pthread.pthread_rwlock_unlock libc.pthread.pthread_rwlock_destroy
// Readers that contend for a free rwlock never block or fail one another.
// Each round releases eight readers at once. Every reader takes the read
// lock and waits until all eight hold it. A reader that loses the state
// update to another reader must retry, not sleep until all readers leave.
// The second phase checks that tryrdlock never reports EBUSY while no writer
// holds or waits for the lock.
// ORACLE: any
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <time.h>

#define NREADERS 8
#define ROUNDS 100
#define TRIES 2000

static pthread_rwlock_t rw;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static int inside, ready, phase, err;
static volatile int go;

static int get(int *p)
{
    pthread_mutex_lock(&mu);
    int v = *p;
    pthread_mutex_unlock(&mu);
    return v;
}

static void add(int *p, int d)
{
    pthread_mutex_lock(&mu);
    *p += d;
    pthread_mutex_unlock(&mu);
}

static void fail(int code)
{
    pthread_mutex_lock(&mu);
    if (!err) err = code;
    pthread_mutex_unlock(&mu);
}

/* wait until *p reaches want; 1 on a 2 s timeout */
static int wait_for(int *p, int want)
{
    struct timespec s, n;
    timespec_get(&s, TIME_UTC);
    for (;;) {
        if (get(p) >= want) return 0;
        timespec_get(&n, TIME_UTC);
        if ((n.tv_sec - s.tv_sec) * 1000000000L + (n.tv_nsec - s.tv_nsec) > 2000000000L) return 1;
        sched_yield();
    }
}

static void *reader(void *arg)
{
    (void)arg;
    add(&ready, 1);
    while (!go)
        sched_yield();
    if (get(&phase) == 0) {
        if (pthread_rwlock_rdlock(&rw) != 0) { fail(1); return 0; }
        add(&inside, 1);
        if (wait_for(&inside, NREADERS)) fail(2);   /* a reader slept on a free lock */
        if (pthread_rwlock_unlock(&rw) != 0) fail(3);
    } else {
        for (int i = 0; i < TRIES; i++) {
            int r = pthread_rwlock_tryrdlock(&rw);
            if (r == EBUSY) { fail(4); return 0; }   /* EBUSY with no writer */
            if (r != 0) { fail(5); return 0; }
            if (pthread_rwlock_unlock(&rw) != 0) { fail(6); return 0; }
        }
    }
    return 0;
}

static int round_trip(int ph)
{
    pthread_t t[NREADERS];
    if (pthread_rwlock_init(&rw, 0) != 0) return 10;
    pthread_mutex_lock(&mu);
    inside = 0;
    ready = 0;
    phase = ph;
    pthread_mutex_unlock(&mu);
    go = 0;
    for (int i = 0; i < NREADERS; i++)
        if (pthread_create(&t[i], 0, reader, 0) != 0) return 11;
    if (wait_for(&ready, NREADERS)) return 12;
    go = 1;
    for (int i = 0; i < NREADERS; i++)
        if (pthread_join(t[i], 0) != 0) return 13;
    if (get(&err)) return 20 + get(&err);
    if (pthread_rwlock_trywrlock(&rw) != 0) return 14;    /* every reader left */
    if (pthread_rwlock_unlock(&rw) != 0) return 15;
    if (pthread_rwlock_destroy(&rw) != 0) return 16;
    return 0;
}

int main(void)
{
    for (int r = 0; r < ROUNDS; r++) {
        int rc = round_trip(0);
        if (rc) return rc;
    }
    for (int r = 0; r < ROUNDS / 10; r++) {
        int rc = round_trip(1);
        if (rc) return rc;
    }
    return 0;
}
