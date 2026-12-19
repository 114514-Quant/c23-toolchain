// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_self libc.pthread.pthread_equal
// pthread_self() in a child equals the handle pthread_create stored, and
// pthread_equal compares handles.
#include <pthread.h>

static pthread_t child_handle;

static void *fn(void *arg) {
	(void)arg;
	if (!pthread_equal(pthread_self(), child_handle))
		return (void *)1L;
	return 0;
}

int main(void) {
	pthread_t t;
	void *r;
	if (pthread_create(&t, 0, fn, 0))
		return 1;
	child_handle = t;
	if (pthread_join(t, &r))
		return 2;
	if (r)
		return 3;
	if (!pthread_equal(pthread_self(), pthread_self()))
		return 4;
	if (pthread_equal(pthread_self(), t))
		return 5;
	return 0;
}
