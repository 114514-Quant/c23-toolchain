// FEATURES: libc.pthread.pthread_detach libc.pthread.pthread_create libc.sched.sched_yield
// A detached thread that exits on its own releases its resources; the main
// thread keeps running afterwards and creates another thread.
#include <pthread.h>
#include <sched.h>

static volatile int stage;

static void *fn(void *arg) {
	(void)arg;
	stage = 1;
	return 0;
}

static void *fn2(void *arg) {
	(void)arg;
	stage = 2;
	return 0;
}

int main(void) {
	pthread_t t;
	if (pthread_create(&t, 0, fn, 0))
		return 1;
	if (pthread_detach(t))
		return 2;
	while (stage < 1)
		sched_yield();
	/* give the detached thread time to exit fully */
	for (int i = 0; i < 100; i++)
		sched_yield();
	if (pthread_create(&t, 0, fn2, 0))
		return 3;
	if (pthread_join(t, 0))
		return 4;
	if (stage != 2)
		return 5;
	return 0;
}
