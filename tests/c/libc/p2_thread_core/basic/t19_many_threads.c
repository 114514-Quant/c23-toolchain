// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// Twenty threads run sequentially; each writes its own slot and the results
// are all correct.
#include <pthread.h>

static long slots[20];

static void *fn(void *arg) {
	long i = (long)arg;
	long acc = 0;
	for (long j = 0; j <= i; j++)
		acc += j;
	slots[i] = acc;
	return 0;
}

int main(void) {
	for (int i = 0; i < 20; i++) {
		pthread_t t;
		if (pthread_create(&t, 0, fn, (void *)(long)i))
			return 1;
		if (pthread_join(t, 0))
			return 2;
	}
	for (int i = 0; i < 20; i++) {
		long want = 0;
		for (long j = 0; j <= i; j++)
			want += j;
		if (slots[i] != want)
			return 3;
	}
	return 0;
}
