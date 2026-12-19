// FEATURES: libc.pthread.pthread_exit libc.pthread.pthread_detach libc.sched.sched_yield
// A detached thread exits through pthread_exit; the process continues.
#include <pthread.h>
#include <sched.h>

static volatile int stage;

static void *fn(void *arg) {
	(void)arg;
	stage = 1;
	pthread_exit((void *)5L);
	stage = 2; /* never runs */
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
	if (stage != 1)
		return 3;
	return 0;
}
