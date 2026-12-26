// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_self libc.pthread.pthread_equal
// pthread_self() in a child equals the handle pthread_create stored, and
// pthread_equal compares handles.  The child records its own handle and the
// parent compares it after pthread_join, which orders the two accesses (the
// parent's store of the handle could otherwise race with the child's read).
#include <pthread.h>

static pthread_t seen;

static void *fn(void *arg) {
	(void)arg;
	seen = pthread_self();
	if (!pthread_equal(seen, pthread_self()))
		return (void *)1L;
	return 0;
}

int main(void) {
	pthread_t t;
	void *r;
	if (pthread_create(&t, 0, fn, 0))
		return 1;
	if (pthread_join(t, &r))
		return 2;
	if (r)
		return 3;
	if (!pthread_equal(seen, t))
		return 6;
	if (!pthread_equal(pthread_self(), pthread_self()))
		return 4;
	if (pthread_equal(pthread_self(), t))
		return 5;
	return 0;
}
