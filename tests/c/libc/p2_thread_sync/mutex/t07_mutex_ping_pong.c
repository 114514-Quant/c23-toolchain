// FEATURES: libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_create libc.pthread.pthread_join libc.sched.sched_yield
// Two threads hand a token strictly alternately through one mutex (ping-pong):
// each turn increments the turn counter, so the sequence stays consistent.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <sched.h>
#include <time.h>

#define N 2000

static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static volatile int turn;          /* whose turn: 0 = A, 1 = B */
static volatile long turn_count;
static int err;

static int spin_wait(int me)
{
    struct timespec start, now;
    timespec_get(&start, TIME_UTC);
    for (;;) {
        if (turn == me) return 0;
        timespec_get(&now, TIME_UTC);
        if (now.tv_sec - start.tv_sec >= 5) return 1;   /* bounded wait */
        sched_yield();
    }
}

static void ping_pong(int me)
{
	for (int i = 0; i < N; i++) {
		if (spin_wait(me)) { err = 3; return; }
		if (pthread_mutex_lock(&m) != 0) { err = 1; return; }
		turn_count++;
		turn = 1 - me;
		if (pthread_mutex_unlock(&m) != 0) { err = 2; return; }
	}
}

static void *a_fn(void *arg) { (void)arg; ping_pong(0); return 0; }
static void *b_fn(void *arg) { (void)arg; ping_pong(1); return 0; }

int main(void)
{
    pthread_t a, b;
    if (pthread_create(&a, 0, a_fn, 0) != 0) return 4;
    if (pthread_create(&b, 0, b_fn, 0) != 0) return 5;
    if (pthread_join(a, 0) != 0) return 6;
    if (pthread_join(b, 0) != 0) return 7;
    if (err) return err;
    if (turn_count != 2 * N) return 8;
    return 0;
}
