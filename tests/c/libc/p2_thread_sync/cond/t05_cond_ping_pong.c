// FEATURES: libc.pthread.pthread_cond_wait libc.pthread.pthread_cond_signal libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_create libc.pthread.pthread_join libc.sched.sched_yield
// Ping-pong through a condition variable: two threads alternate turns, each
// waiting for its own flag and signalling the other's.
// ORACLE: any
#include <pthread.h>
#include <sched.h>
#include <time.h>

#define N 1000

static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static volatile int turn;          /* 0 = A's turn, 1 = B's turn */
static volatile long turns_done;
static int err;

static int spin_wait(int me)
{
    struct timespec s, n;
    timespec_get(&s, TIME_UTC);
    for (;;) {
        if (turn == me) return 0;
        timespec_get(&n, TIME_UTC);
        if (n.tv_sec - s.tv_sec >= 5) return 1;
        sched_yield();
    }
}

static void player(int me)
{
    for (int i = 0; i < N; i++) {
        if (pthread_mutex_lock(&m) != 0) { err = 1; return; }
        while (turn != me)
            if (pthread_cond_wait(&cv, &m) != 0) { err = 2; pthread_mutex_unlock(&m); return; }
        turns_done++;
        turn = 1 - me;
        if (pthread_cond_signal(&cv) != 0) { err = 3; pthread_mutex_unlock(&m); return; }
        if (pthread_mutex_unlock(&m) != 0) { err = 4; return; }
    }
}

static void *a_fn(void *arg) { (void)arg; player(0); return 0; }
static void *b_fn(void *arg) { (void)arg; player(1); return 0; }

int main(void)
{
    pthread_t a, b;
    if (pthread_create(&a, 0, a_fn, 0) != 0) return 5;
    if (pthread_create(&b, 0, b_fn, 0) != 0) return 6;
    if (pthread_join(a, 0) != 0) return 7;
    if (pthread_join(b, 0) != 0) return 8;
    if (err) return err;
    if (turns_done != 2 * N) return 9;
    return 0;
}
