// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// D3 regression: a block-scope `static _Thread_local` (no initializer, so it
// lives in .tbss with p_filesz == 0) must be addressable and per-thread in a
// child thread — the child's TLS block/TCB layout and thread pointer must
// match the main thread's, otherwise the fs-relative access faults.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>

static void *worker(void *arg)
{
	static _Thread_local int counter; /* zero-initialized, block scope */
	static _Thread_local long stamp;
	(void)arg;
	if (counter != 0 || stamp != 0)
		return (void *)1L; /* not zeroed in the child */
	for (int i = 0; i < 50; i++)
		counter++;
	stamp = 12345;
	if (counter != 50 || stamp != 12345)
		return (void *)2L;
	return 0;
}

int main(void)
{
	static _Thread_local int main_counter;
	main_counter = -3;
	pthread_t t1, t2;
	if (pthread_create(&t1, 0, worker, 0) != 0)
		return 4;
	if (pthread_create(&t2, 0, worker, 0) != 0)
		return 5;
	for (int i = 0; i < 50; i++)
		main_counter++;
	if (main_counter != 47)
		return 9;
	void *r1 = 0, *r2 = 0;
	if (pthread_join(t1, &r1) != 0)
		return 6;
	if (pthread_join(t2, &r2) != 0)
		return 7;
	if (r1)
		return 10 + (int)(long)r1;
	if (r2)
		return 20 + (int)(long)r2;
	if (main_counter != 47)
		return 8; /* workers' writes leaked into main's instance */
	return 0;
}
