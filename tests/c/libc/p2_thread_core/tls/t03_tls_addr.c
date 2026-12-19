// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// The address of a thread_local differs per thread and is stable within
// one thread.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>
#include <stdio.h>

static thread_local int slot;

static void *fn(void *arg) {
	void *main_addr = *(void **)arg;
	if (&slot == main_addr)
		return (void *)1L;
	void *again = &slot;
	if (again != &slot)
		return (void *)2L;
	return 0;
}

int main(void) {
	void *m = &slot;
	pthread_t t1, t2;
	if (pthread_create(&t1, 0, fn, &m))
		return 1;
	if (pthread_create(&t2, 0, fn, &m))
		return 2;
	void *r1, *r2;
	if (pthread_join(t1, &r1) || r1)
		return 3;
	if (pthread_join(t2, &r2) || r2)
		return 4;
	if (m != &slot) /* main's own address is stable */
		return 3;
	printf("ok\n");
	return 0;
}
