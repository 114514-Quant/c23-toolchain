// FEATURES: libc.pthread.pthread_key_create libc.pthread.pthread_setspecific
// FEATURES2: libc.pthread.pthread_getspecific libc.pthread.pthread_create
// FEATURES3: libc.pthread.pthread_join
// The key destructor runs once at thread exit with the thread's value.
#include <pthread.h>

static pthread_key_t key;
static volatile int dtor_calls;
static volatile long dtor_value = -1;

static void dtor(void *v) {
	dtor_calls++;
	dtor_value = (long)v;
}

static void *fn(void *arg) {
	(void)arg;
	if (pthread_setspecific(key, (void *)77L))
		return (void *)1L;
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
	if (dtor_calls != 1 || dtor_value != 77L)
		return 13;
	return 0;
}
