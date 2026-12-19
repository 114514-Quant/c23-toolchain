// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join libc.pthread.pthread_self
// D1 regression: a thread_local with an initializer (.tdata) must be copied
// into the child thread's TLS block, so the child sees the initializer value
// and its writes stay private to it.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>

thread_local int g_init = 42;

static void *worker(void *arg)
{
	(void)arg;
	if (g_init != 42)
		return (void *)1L; /* initializer not copied into child TLS */
	g_init = 7;
	if (g_init != 7)
		return (void *)2L;
	return 0;
}

int main(void)
{
	if (g_init != 42)
		return 3;
	g_init = -1;
	pthread_t t;
	if (pthread_create(&t, 0, worker, 0) != 0)
		return 4;
	void *r = 0;
	if (pthread_join(t, &r) != 0)
		return 5;
	if (r)
		return 10 + (int)(long)r; /* 11: child saw garbage; 12: child write lost */
	if (g_init != -1)
		return 8; /* child's write leaked into main's instance */
	return 0;
}
