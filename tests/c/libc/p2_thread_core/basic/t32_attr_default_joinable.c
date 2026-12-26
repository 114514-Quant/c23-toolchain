// FEATURES: libc.pthread.pthread_attr_init libc.pthread.pthread_attr_getdetachstate
// FEATURES2: libc.pthread.PTHREAD_CREATE_JOINABLE libc.pthread.pthread_create
// A default attribute object yields a joinable thread.
#include <pthread.h>
#include <errno.h>

static volatile int ran;

static void *fn(void *arg) {
	(void)arg;
	ran = 1;
	return 0;
}

int main(void) {
	pthread_attr_t a;
	int ds = -1;
	if (pthread_attr_init(&a))
		return 1;
	if (pthread_attr_getdetachstate(&a, &ds))
		return 2;
	if (ds != PTHREAD_CREATE_JOINABLE)
		return 3;
	pthread_t t;
	if (pthread_create(&t, &a, fn, 0))
		return 4;
	void *r;
	if (pthread_join(t, &r))
		return 5;
	if (!ran)
		return 6;
	/* joining an already joined thread is undefined; do not do it */
	errno = 0;
	return 0;
}
