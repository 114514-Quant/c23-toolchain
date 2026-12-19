// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_detach libc.sched.sched_yield
// A detached thread runs to completion on its own; the main thread observes
// its side effect without joining.
#include <pthread.h>
#include <sched.h>

static volatile int done;

static void *fn(void *arg) {
	(void)arg;
	for (volatile int i = 0; i < 1000; i++)
		;
	done = 1;
	return 0;
}

int main(void) {
	pthread_t t;
	if (pthread_create(&t, 0, fn, 0))
		return 1;
	if (pthread_detach(t))
		return 2;
	while (!done)
		sched_yield();
	return 0;
}
