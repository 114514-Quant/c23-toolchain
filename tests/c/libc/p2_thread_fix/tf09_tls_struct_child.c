// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// D1 regression, aggregate type: a thread_local struct with an initializer
// must be fully copied into the child's TLS block, byte for byte.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>
#include <string.h>

struct state {
	int a;
	char b[8];
	long c;
	short d[4];
};

thread_local struct state s = {1, {2, 3, 4, 5, 6, 7, 8, 9}, 10L, {11, 12, 13, 14}};

static void *worker(void *arg)
{
	(void)arg;
	if (s.a != 1)
		return (void *)1L;
	for (int i = 0; i < 8; i++)
		if (s.b[i] != (char)(i + 2))
			return (void *)2L;
	if (s.c != 10L)
		return (void *)3L;
	for (int i = 0; i < 4; i++)
		if (s.d[i] != (short)(i + 11))
			return (void *)4L;
	s.a = 99;
	s.c = 100L;
	if (s.a != 99 || s.c != 100L)
		return (void *)5L;
	return 0;
}

int main(void)
{
	struct state expect;
	memset(&expect, 0, sizeof(expect));
	if (s.a != 1)
		return 6;
	pthread_t t;
	if (pthread_create(&t, 0, worker, 0) != 0)
		return 7;
	void *r = 0;
	if (pthread_join(t, &r) != 0)
		return 8;
	if (r)
		return 10 + (int)(long)r;
	if (s.a != 1 || s.c != 10L)
		return 9; /* child's writes leaked into main's instance */
	return 0;
}
