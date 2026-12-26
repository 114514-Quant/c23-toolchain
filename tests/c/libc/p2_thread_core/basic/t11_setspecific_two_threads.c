// FEATURES: libc.pthread.pthread_setspecific libc.pthread.pthread_getspecific
// FEATURES2: libc.pthread.pthread_create libc.pthread.pthread_join
// Each thread sees its own pthread_setspecific value.
#include <pthread.h>

static pthread_key_t key;

static void *fn(void *arg) {
	long v = (long)arg;
	if (pthread_setspecific(key, (void *)(v * 10)))
		return (void *)1L;
	void *got = pthread_getspecific(key);
	if ((long)got != v * 10)
		return (void *)2L;
	for (volatile int i = 0; i < 1000; i++)
		; /* let the other thread run meanwhile */
	if ((long)pthread_getspecific(key) != v * 10)
		return (void *)3L;
	return 0;
}

int main(void) {
	if (pthread_key_create(&key, 0))
		return 10;
	pthread_t t1, t2;
	void *r1, *r2;
	if (pthread_create(&t1, 0, fn, (void *)1L))
		return 11;
	if (pthread_create(&t2, 0, fn, (void *)2L))
		return 11;
	if (pthread_join(t1, &r1) || r1)
		return 12;
	if (pthread_join(t2, &r2) || r2)
		return 13;
	if (pthread_getspecific(key) != 0)
		return 14; /* main never set it */
	return 0;
}
