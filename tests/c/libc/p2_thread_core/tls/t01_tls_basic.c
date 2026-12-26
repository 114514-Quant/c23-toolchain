// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// A thread_local variable has one instance per thread; writes in one
// thread are invisible to the others.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>
#include <stdio.h>

static thread_local int counter;
static thread_local long id;

static void *fn(void *arg) {
	counter = (long)arg;
	id = (long)arg;
	for (int i = 0; i < 100; i++)
		counter++;
	if (counter != (long)arg + 100 || id != (long)arg)
		return (void *)1L;
	return 0;
}

int main(void) {
	counter = -5;
	pthread_t t1, t2;
	if (pthread_create(&t1, 0, fn, (void *)1L))
		return 1;
	if (pthread_create(&t2, 0, fn, (void *)2L))
		return 2;
	void *r1, *r2;
	if (pthread_join(t1, &r1) || r1)
		return 3;
	if (pthread_join(t2, &r2) || r2)
		return 4;
	if (counter != -5 || id != 0) /* main's instances untouched */
		return 5;
	printf("ok\n");
	return 0;
}

