// FEATURES: libc.pthread.pthread_attr_init libc.pthread.pthread_attr_setdetachstate
// FEATURES2: libc.pthread.PTHREAD_CREATE_DETACHED libc.pthread.pthread_create
// A thread created with a detached attribute runs without ever being joined.
#include <pthread.h>
#include <sched.h>

static volatile int done;

static void *fn(void *arg) {
	(void)arg;
	done = 1;
	return 0;
}

int main(void) {
	pthread_attr_t a;
	if (pthread_attr_init(&a))
		return 1;
	if (pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED))
		return 2;
	pthread_t t;
	if (pthread_create(&t, &a, fn, 0))
		return 3;
	while (!done)
		sched_yield();
	return 0;
}
