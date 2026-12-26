// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// D1 regression, isolation variant: several threads each start from the same
// initializer and mutate their own instance independently.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>

thread_local int balance = 100;

static void *worker(void *arg)
{
	long id = (long)arg;
	for (int i = 0; i < 100; i++)
		balance += id + 1; /* thread 0 adds 1, thread 1 adds 2, ... */
	if (balance != 100 + 100 * (id + 1))
		return (void *)(long)(id + 1);
	return 0;
}

int main(void)
{
	if (balance != 100)
		return 3;
	pthread_t t[3];
	for (long i = 0; i < 3; i++)
		if (pthread_create(&t[i], 0, worker, (void *)i) != 0)
			return 4;
	for (int i = 0; i < 3; i++) {
		void *r = 0;
		if (pthread_join(t[i], &r) != 0)
			return 5;
		if (r)
			return 10 + (int)(long)r;
	}
	if (balance != 100)
		return 8; /* workers' writes leaked into main's instance */
	return 0;
}
