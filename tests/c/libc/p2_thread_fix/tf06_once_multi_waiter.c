// FEATURES: libc.pthread.pthread_once libc.pthread.pthread_create libc.pthread.pthread_join
// D4 regression, multi-waiter pthread_once: while the winner runs init, the
// losers must futex-wait (not spin-and-miss the wake), so every caller —
// winner and waiters alike — returns only after init has completed. The init
// body sleeps to make losers actually block on the running state.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
// TIMEOUT: 30
#include <pthread.h>

static pthread_once_t once = PTHREAD_ONCE_INIT;
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static int init_calls;
static int passed_through;
static int total = 8;

static void init(void)
{
	pthread_mutex_lock(&m);
	init_calls++;
	pthread_mutex_unlock(&m);
	struct timespec dl;
	timespec_get(&dl, TIME_UTC);
	dl.tv_nsec += 50 * 1000000L;
	if (dl.tv_nsec >= 1000000000L) {
		dl.tv_nsec -= 1000000000L;
		dl.tv_sec += 1;
	}
	pthread_mutex_t sleep_m = PTHREAD_MUTEX_INITIALIZER;
	pthread_cond_t sleep_c = PTHREAD_COND_INITIALIZER;
	pthread_mutex_lock(&sleep_m);
	pthread_cond_timedwait(&sleep_c, &sleep_m, &dl);
	pthread_mutex_unlock(&sleep_m);
}

static void *worker(void *arg)
{
	(void)arg;
	pthread_once(&once, init);
	pthread_mutex_lock(&m);
	if (init_calls != 1)
		passed_through -= 100; /* ran before init finished?! */
	passed_through++;
	pthread_mutex_unlock(&m);
	return 0;
}

int main(void)
{
	pthread_t t[8];
	for (int i = 0; i < 8; i++)
		if (pthread_create(&t[i], 0, worker, 0) != 0)
			return 4;
	for (int i = 0; i < 8; i++)
		if (pthread_join(t[i], 0) != 0)
			return 5;
	if (init_calls != 1)
		return 6; /* init ran more than once */
	if (passed_through != total)
		return 7; /* some caller returned before init completed */
	/* A second pthread_once on the completed control is a no-op. */
	pthread_once(&once, init);
	if (init_calls != 1)
		return 8;
	return 0;
}
