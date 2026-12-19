// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// TLS alignment regression: an over-aligned thread_local (_Alignas(64)) must
// be 64-byte aligned in every thread (the linker's TLS segment alignment is
// part of the thread-pointer offset math) and stay per-thread.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>
#include <stdio.h>

_Alignas(64) thread_local int aligned = 11;

static void *worker(void *arg)
{
	(void)arg;
	if ((unsigned long)&aligned % 64 != 0)
		return (void *)1L;
	if (aligned != 11)
		return (void *)2L; /* initializer not visible in child */
	aligned = 22;
	if (aligned != 22)
		return (void *)3L;
	return 0;
}

int main(void)
{
	if ((unsigned long)&aligned % 64 != 0) {
		printf("main misaligned %p\n", &aligned);
		return 4;
	}
	pthread_t t1, t2;
	if (pthread_create(&t1, 0, worker, 0) != 0)
		return 5;
	if (pthread_create(&t2, 0, worker, 0) != 0)
		return 6;
	void *r1 = 0, *r2 = 0;
	if (pthread_join(t1, &r1) != 0)
		return 7;
	if (pthread_join(t2, &r2) != 0)
		return 8;
	if (r1)
		return 10 + (int)(long)r1;
	if (r2)
		return 20 + (int)(long)r2;
	if (aligned != 11)
		return 9; /* workers' writes leaked into main's instance */
	return 0;
}
