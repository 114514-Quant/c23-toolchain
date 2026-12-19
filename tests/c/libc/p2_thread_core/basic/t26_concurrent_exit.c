// FEATURES: libc.pthread.pthread_exit libc.pthread.pthread_join
// Several threads exit through pthread_exit with distinct values.
#include <pthread.h>

#define N 5

static void *fn(void *arg) {
	pthread_exit((void *)(long)(10 + (long)arg));
	return 0;
}

int main(void) {
	pthread_t t[N];
	for (long i = 0; i < N; i++)
		if (pthread_create(&t[i], 0, fn, (void *)i))
			return 1;
	for (long i = 0; i < N; i++) {
		void *r = 0;
		if (pthread_join(t[i], &r))
			return 2;
		if ((long)r != 10 + i)
			return 3;
	}
	return 0;
}
