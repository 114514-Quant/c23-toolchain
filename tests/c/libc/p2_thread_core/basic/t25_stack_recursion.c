// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// FEATURES2: libc.pthread.pthread_attr_init libc.pthread.pthread_attr_setstacksize
// A thread with an explicit 64 KiB stack runs a bounded recursion.
#include <pthread.h>

static pthread_attr_t attr;

static long recurse(long n) {
	if (n == 0)
		return 0;
	volatile char pad[64];
	pad[0] = (char)n;
	return n + recurse(n - 1);
}

static void *fn(void *arg) {
	(void)arg;
	if (recurse(200) != 20100L)
		return (void *)1L;
	return 0;
}

int main(void) {
	if (pthread_attr_init(&attr))
		return 1;
	if (pthread_attr_setstacksize(&attr, 65536))
		return 2;
	pthread_t t;
	void *r;
	if (pthread_create(&t, &attr, fn, 0))
		return 3;
	if (pthread_join(t, &r) || r)
		return 4;
	return 0;
}
