// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// A non-main thread can join another thread.
#include <pthread.h>

static pthread_t other;
static volatile int other_done;

static void *joiner(void *arg) {
	(void)arg;
	if (pthread_self() == (pthread_t)0)
		return (void *)9L;
	if (other == (pthread_t)0)
		return (void *)1L;
	if (pthread_join(other, 0))
		return (void *)2L;
	if (!other_done)
		return (void *)3L;
	return 0;
}

static void *worker(void *arg) {
	(void)arg;
	other_done = 1;
	return 0;
}

int main(void) {
	if (pthread_create(&other, 0, worker, 0))
		return 1;
	pthread_t j;
	if (pthread_create(&j, 0, joiner, 0))
		return 2;
	void *r;
	if (pthread_join(j, &r) || r)
		return 3;
	/* other was joined by joiner; main must not touch it again */
	return 0;
}
