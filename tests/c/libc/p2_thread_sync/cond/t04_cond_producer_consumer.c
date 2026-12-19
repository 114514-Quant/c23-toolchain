// FEATURES: libc.pthread.pthread_cond_wait libc.pthread.pthread_cond_signal libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_create libc.pthread.pthread_join
// Producer/consumer: the consumer waits until the producer publishes a value
// through the condition variable, then both sides verify the handoff.
// ORACLE: any
#include <pthread.h>
#include <sched.h>
#include <time.h>

static pthread_mutex_t m;
static pthread_cond_t c;
static volatile long value;
static volatile int parked, produced, consumed, err;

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

static void *consumer(void *arg)
{
    (void)arg;
    if (pthread_mutex_lock(&m) != 0) { err = 1; return 0; }
    parked = 1;
    while (!produced)
        if (pthread_cond_wait(&c, &m) != 0) { err = 2; break; }
    if (value != 123456789L) err = 3;
    consumed = 1;
    pthread_mutex_unlock(&m);
    return 0;
}

int main(void)
{
    pthread_t t;
    if (pthread_mutex_init(&m, 0) != 0) return 4;
    if (pthread_cond_init(&c, 0) != 0) return 5;
    if (pthread_create(&t, 0, consumer, 0) != 0) return 6;
    spin_until(&parked);                        /* best effort: cond covers both orders */
    pthread_mutex_lock(&m);
    produced = 1;
    value = 123456789L;
    pthread_mutex_unlock(&m);
    if (pthread_cond_signal(&c) != 0) return 7;
    if (pthread_join(t, 0) != 0) return 8;
    if (err) return err;
    if (!consumed) return 9;
    return 0;
}
