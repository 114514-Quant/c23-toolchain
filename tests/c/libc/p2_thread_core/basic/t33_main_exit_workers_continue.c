// FEATURES: libc.pthread.pthread_exit libc.pthread.pthread_create libc.stdio.printf
// pthread_exit in the main thread ends only the main thread: the worker
// keeps running, prints, and the process exits with status 0 when the last
// thread terminates (the main thread's retval is not the exit status).
#include <pthread.h>
#include <stdio.h>

static volatile int main_done;

static void *worker(void *arg) {
	(void)arg;
	while (!main_done)
		; /* wait until the main thread is about to exit */
	printf("worker alive after main pthread_exit\n");
	return 0;
}

int main(void) {
	pthread_t t;
	if (pthread_create(&t, 0, worker, 0))
		return 2;
	main_done = 1;
	pthread_exit(0);
	return 3; /* never reached */
}
