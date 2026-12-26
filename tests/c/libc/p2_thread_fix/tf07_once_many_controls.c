// FEATURES: libc.pthread.pthread_once libc.pthread.pthread_create libc.pthread.pthread_join
// pthread_once across many controls and repeated calls: each control's init
// runs exactly once even when several threads race on it, and a completed
// control never re-runs init.
// MODE: run
// TIMEOUT: 30
#include <pthread.h>

#define CONTROLS 10
#define RACERS 4

static pthread_once_t once[CONTROLS] = {
	PTHREAD_ONCE_INIT, PTHREAD_ONCE_INIT, PTHREAD_ONCE_INIT, PTHREAD_ONCE_INIT,
	PTHREAD_ONCE_INIT, PTHREAD_ONCE_INIT, PTHREAD_ONCE_INIT, PTHREAD_ONCE_INIT,
	PTHREAD_ONCE_INIT, PTHREAD_ONCE_INIT,
};
static int init_calls[CONTROLS];
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

#define MAKE_INIT(n)                                                          \
	static void init##n(void)                                             \
	{                                                                     \
		pthread_mutex_lock(&m);                                       \
		init_calls[n]++;                                              \
		pthread_mutex_unlock(&m);                                     \
	}

MAKE_INIT(0)
MAKE_INIT(1)
MAKE_INIT(2)
MAKE_INIT(3)
MAKE_INIT(4)
MAKE_INIT(5)
MAKE_INIT(6)
MAKE_INIT(7)
MAKE_INIT(8)
MAKE_INIT(9)

static void (*const inits[CONTROLS])(void) = {
	init0, init1, init2, init3, init4, init5, init6, init7, init8, init9,
};

/* Each racer runs pthread_once on control `idx` twice. */
static void *worker(void *arg)
{
	long idx = (long)arg;
	pthread_once(&once[idx], inits[idx]);
	pthread_once(&once[idx], inits[idx]);
	return 0;
}

int main(void)
{
	pthread_t t[RACERS];
	for (int c = 0; c < CONTROLS; c++) {
		for (int i = 0; i < RACERS; i++)
			if (pthread_create(&t[i], 0, worker, (void *)(long)c) != 0)
				return 4;
		for (int i = 0; i < RACERS; i++)
			if (pthread_join(t[i], 0) != 0)
				return 5;
		if (init_calls[c] != 1)
			return 6 + c; /* control c: init ran %d times, not once */
	}
	return 0;
}
