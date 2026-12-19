// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// ORACLE: none
// Implementation-internal test: __c23_threads_started is a libc-internal
// symbol, so no external oracle (gcc/glibc) can link this file. It counts
// the threads created besides the main thread.
#include <pthread.h>

extern volatile int __c23_threads_started;

static void *fn(void *arg) { return arg; }

int main(void) {
	if (__c23_threads_started != 0)
		return 1;
	pthread_t t;
	if (pthread_create(&t, 0, fn, 0))
		return 2;
	if (pthread_join(t, 0))
		return 3;
	if (__c23_threads_started != 1)
		return 4;
	if (pthread_create(&t, 0, fn, 0))
		return 5;
	if (pthread_join(t, 0))
		return 6;
	if (__c23_threads_started != 2)
		return 7;
	return 0;
}
