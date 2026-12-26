#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.pthread.pthread_rwlock_init libc.pthread.pthread_rwlock_wrlock libc.pthread.pthread_rwlock_rdlock libc.pthread.pthread_rwlock_unlock libc.pthread.pthread_create libc.pthread.pthread_join
// A writer excludes readers: while the write-held section is open, no reader
// can be inside (the shared counter stays at its pre-section value), and the
// readers all get in afterwards.  The shared counters are updated under a
// mutex: the two readers may hold the read lock at the same time, so a plain
// ++/-- could lose an update, and a reader that sees the other reader's count
// is not a violation (only the writer's marker 100 is).
// ORACLE: any
#include <errno.h>
#include <stdint.h>
#include <pthread.h>
#include <sched.h>
#include <time.h>

static pthread_rwlock_t rw;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;   /* guards inside/violations */
static volatile int inside, violations, err;
static volatile int writer_open, writer_closed, parked[2], reader_done[2];

static int spin_until(volatile int *flag)
{
    struct timespec s, n;
    timespec_get(&s, TIME_UTC);
    for (;;) {
        if (*flag) return 0;
        timespec_get(&n, TIME_UTC);
        if (n.tv_sec - s.tv_sec >= 5) return 1;
        sched_yield();
    }
}

static void *writer(void *arg)
{
    (void)arg;
    if (pthread_rwlock_wrlock(&rw) != 0) { err = 1; return 0; }
    pthread_mutex_lock(&mu);
    inside = 100;                       /* marker only the writer writes */
    pthread_mutex_unlock(&mu);
    writer_open = 1;
    while (!writer_closed)
        sched_yield();
    pthread_mutex_lock(&mu);
    inside = 0;
    pthread_mutex_unlock(&mu);
    if (pthread_rwlock_unlock(&rw) != 0) err = 2;
    return 0;
}

static void *reader(void *arg)
{
    int me = (int)(intptr_t)arg;
    parked[me] = 1;
    while (!writer_closed)              /* wait for the writer to finish */
        sched_yield();
    if (pthread_rwlock_rdlock(&rw) != 0) { err = 3; return 0; }
    pthread_mutex_lock(&mu);
    if (inside >= 100) violations++;    /* writer marker still visible */
    inside++;
    if (inside > 2) violations++;       /* at most two readers here */
    inside--;
    pthread_mutex_unlock(&mu);
    reader_done[me] = 1;
    if (pthread_rwlock_unlock(&rw) != 0) err = 4;
    return 0;
}

int main(void)
{
    pthread_t tw, tr[2];
    if (pthread_rwlock_init(&rw, 0) != 0) return 5;
    if (pthread_create(&tw, 0, writer, 0) != 0) return 6;
    for (int i = 0; i < 2; i++)
        if (pthread_create(&tr[i], 0, reader, (void *)(intptr_t)i) != 0) return 7;
    for (int i = 0; i < 2; i++)
        if (spin_until(&parked[i])) return 8;
    if (spin_until(&writer_open)) return 9;     /* writer never opened */
    pthread_mutex_lock(&mu);
    if (inside != 100) violations++;            /* a reader slipped in early */
    pthread_mutex_unlock(&mu);
    writer_closed = 1;
    if (pthread_join(tw, 0) != 0) return 10;
    for (int i = 0; i < 2; i++)
        if (spin_until(&reader_done[i])) return 11;
    if (err) return err;
    if (violations) return 12;
    return 0;
}
