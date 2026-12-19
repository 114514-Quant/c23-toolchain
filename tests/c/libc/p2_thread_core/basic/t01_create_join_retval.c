// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// Two threads run concurrently and their return values come back through
// pthread_join.
#include <pthread.h>

static void *worker(void *arg) {
	long n = (long)arg, sum = 0;
	for (long i = 0; i < n; i++)
		sum += i;
	return (void *)sum;
}

int main(void) {
	pthread_t t1, t2;
	if (pthread_create(&t1, 0, worker, (void *)100000L))
		return 1;
	if (pthread_create(&t2, 0, worker, (void *)50000L))
		return 2;
	void *a = 0, *b = 0;
	if (pthread_join(t1, &a))
		return 3;
	if (pthread_join(t2, &b))
		return 4;
	if ((long)a != 4999950000L)
		return 5;
	if ((long)b != 1249975000L)
		return 6;
	return 0;
}
