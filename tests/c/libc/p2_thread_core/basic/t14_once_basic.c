// FEATURES: libc.pthread.pthread_once libc.pthread.PTHREAD_ONCE_INIT
// FEATURES2: libc.pthread.pthread_create libc.pthread.pthread_join
// Four threads race on pthread_once; the initialiser runs exactly once.
#include <pthread.h>

static pthread_once_t once = PTHREAD_ONCE_INIT;
static volatile int count;

static void init(void) { count++; }

static void *fn(void *arg) {
	(void)arg;
	pthread_once(&once, init);
	return 0;
}

int main(void) {
	pthread_t t[4];
	for (int i = 0; i < 4; i++)
		if (pthread_create(&t[i], 0, fn, 0))
			return 1;
	for (int i = 0; i < 4; i++) {
		void *r;
		if (pthread_join(t[i], &r) || r)
			return 2;
	}
	if (count != 1)
		return 3;
	return 0;
}
