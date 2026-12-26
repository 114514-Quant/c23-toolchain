// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// Eight threads run concurrently, each writing only its own slot (no shared
// mutable state, so no locking is needed).
#include <pthread.h>

#define N 8

static volatile long slots[N];

static void *fn(void *arg) {
	long i = (long)arg;
	for (volatile int r = 0; r < 2000; r++)
		slots[i] = slots[i] + 1;
	return 0;
}

int main(void) {
	pthread_t t[N];
	for (int i = 0; i < N; i++)
		if (pthread_create(&t[i], 0, fn, (void *)(long)i))
			return 1;
	for (int i = 0; i < N; i++)
		if (pthread_join(t[i], 0))
			return 2;
	for (int i = 0; i < N; i++)
		if (slots[i] != 2000)
			return 3;
	return 0;
}
