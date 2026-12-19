// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// D1/D3 regression, stress: several threads each build up their own instance
// of a file-scope initialized thread_local and a block-scope uninitialized
// one over many iterations; every thread's final values must be its own and
// main's instances must be untouched.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>

thread_local long acc = 7; /* .tdata: initializer copied per thread */

#define N 4
#define ITERS 1000

static void *worker(void *arg)
{
	static _Thread_local long acc2; /* block scope: zeroed per thread */
	long id = (long)arg;
	for (int i = 0; i < ITERS; i++) {
		acc += id + 1;
		acc2 += id + 1;
	}
	if (acc != 7 + (long)ITERS * (id + 1))
		return (void *)(long)(id + 1);
	if (acc2 != (long)ITERS * (id + 1))
		return (void *)(long)(N + 1 + id + 1);
	return 0;
}

int main(void)
{
	static _Thread_local long acc2; /* block scope: zeroed per thread */
	if (acc != 7 || acc2 != 0)
		return 3;
	pthread_t t[N];
	for (long i = 0; i < N; i++)
		if (pthread_create(&t[i], 0, worker, (void *)i) != 0)
			return 4;
	for (int i = 0; i < N; i++) {
		void *r = 0;
		if (pthread_join(t[i], &r) != 0)
			return 5;
		if (r) {
			long e = (long)r;
			if (e > N)
				return 100 + (int)(e - N); /* acc2 wrong in worker e-N */
			return 10 + (int)e;            /* acc wrong in worker e */
		}
	}
	if (acc != 7 || acc2 != 0)
		return 9; /* workers' writes leaked into main's instances */
	return 0;
}
