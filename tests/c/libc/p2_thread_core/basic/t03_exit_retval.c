// FEATURES: libc.pthread.pthread_exit libc.pthread.pthread_join
// pthread_exit ends the thread with the given value; code after it never
// runs.
#include <pthread.h>

static void *fn(void *arg) {
	(void)arg;
	pthread_exit((void *)42L);
	return (void *)99L;
}

int main(void) {
	pthread_t t;
	void *r = 0;
	if (pthread_create(&t, 0, fn, 0))
		return 1;
	if (pthread_join(t, &r))
		return 2;
	if ((long)r != 42L)
		return 3;
	return 0;
}
