// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// D1 regression, mixed image: a child's TLS block must contain both the
// copied initializer bytes (.tdata) and zeroed space for the uninitialized
// objects (.tbss), at the offsets the linker computed.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>
#include <stddef.h>

thread_local int with_init = 5;
thread_local char with_init_arr[8] = {1, 2, 3, 4, 5, 6, 7, 8};

static void *worker(void *arg)
{
	static _Thread_local int zeroed;
	static _Thread_local long zeroed_arr[4];
	(void)arg;
	if (with_init != 5)
		return (void *)1L;
	for (int i = 0; i < 8; i++)
		if (with_init_arr[i] != i + 1)
			return (void *)2L;
	if (zeroed != 0)
		return (void *)3L;
	for (int i = 0; i < 4; i++)
		if (zeroed_arr[i] != 0)
			return (void *)4L;
	with_init = 6;
	zeroed = 7;
	if (with_init != 6 || zeroed != 7)
		return (void *)5L;
	return 0;
}

int main(void)
{
	if (with_init != 5)
		return 6;
	pthread_t t;
	if (pthread_create(&t, 0, worker, 0) != 0)
		return 7;
	void *r = 0;
	if (pthread_join(t, &r) != 0)
		return 8;
	if (r)
		return 10 + (int)(long)r;
	if (with_init != 5)
		return 9; /* child's write leaked into main's instance */
	return 0;
}
