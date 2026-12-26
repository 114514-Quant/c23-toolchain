// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// A thread returns a pointer to thread-local storage of its own (a local of
// the start routine would die, so it returns a pointer to a static table
// entry indexed by its argument).
#include <pthread.h>

static long table[4];

static void *fn(void *arg) {
	long i = (long)arg;
	table[i] = i * i;
	return &table[i];
}

int main(void) {
	for (long i = 1; i < 4; i++) {
		pthread_t t;
		if (pthread_create(&t, 0, fn, (void *)i))
			return 1;
		void *r;
		if (pthread_join(t, &r))
			return 2;
		if (r != (void *)&table[i])
			return 3;
		if (*(long *)r != i * i)
			return 4;
	}
	return 0;
}
