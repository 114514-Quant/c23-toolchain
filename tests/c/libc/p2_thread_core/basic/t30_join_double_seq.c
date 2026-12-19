// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// Sequential create/join cycles reuse thread resources without leaking
// (100 rounds).
#include <pthread.h>

static void *fn(void *arg) {
	(*(volatile int *)arg)++;
	return 0;
}

int main(void) {
	volatile int count = 0;
	for (int i = 0; i < 100; i++) {
		pthread_t t;
		if (pthread_create(&t, 0, fn, (void *)&count))
			return 1;
		if (pthread_join(t, 0))
			return 2;
	}
	if (count != 100)
		return 3;
	return 0;
}
