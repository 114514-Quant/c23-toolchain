#define _DEFAULT_SOURCE
// FEATURES: libc.pthread.pthread_key_create libc.pthread.pthread_setspecific
// FEATURES2: libc.pthread.pthread_getspecific libc.pthread.pthread_join
// FEATURES3: libc.pthread.pthread_create
// A destructor that re-sets its value runs PTHREAD_DESTRUCTOR_ITERATIONS
// rounds, then stops. POSIX puts PTHREAD_DESTRUCTOR_ITERATIONS in
// <limits.h>; glibc's <pthread.h> does not provide it, so include both.
#include <limits.h>
#include <pthread.h>

static pthread_key_t key;
static volatile int rounds;

static void dtor(void *v) {
	rounds++;
	if (rounds < PTHREAD_DESTRUCTOR_ITERATIONS)
		pthread_setspecific(key, v); /* ask for another round */
}

static void *fn(void *arg) {
	(void)arg;
	pthread_setspecific(key, (void *)1L);
	return 0;
}

int main(void) {
	if (pthread_key_create(&key, dtor))
		return 10;
	pthread_t t;
	void *r;
	if (pthread_create(&t, 0, fn, 0))
		return 11;
	if (pthread_join(t, &r) || r)
		return 12;
	if (rounds != PTHREAD_DESTRUCTOR_ITERATIONS)
		return 13;
	return 0;
}
