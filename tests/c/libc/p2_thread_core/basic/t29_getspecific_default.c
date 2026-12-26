// FEATURES: libc.pthread.pthread_getspecific libc.pthread.pthread_key_create
// An unset key reads as NULL in every thread.
#include <pthread.h>

static pthread_key_t key;

static void *fn(void *arg) {
	(void)arg;
	if (pthread_getspecific(key) != NULL)
		return (void *)1L;
	return 0;
}

int main(void) {
	if (pthread_key_create(&key, 0))
		return 10;
	pthread_t t;
	void *r;
	if (pthread_create(&t, 0, fn, 0))
		return 11;
	if (pthread_join(t, &r) || r)
		return 12;
	if (pthread_getspecific(key) != NULL)
		return 13;
	return 0;
}
