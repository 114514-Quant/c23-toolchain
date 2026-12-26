// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// pthread_join with a NULL second argument.
#include <pthread.h>

static void *fn(void *arg) { return arg; }

int main(void) {
	pthread_t t;
	if (pthread_create(&t, 0, fn, (void *)123L))
		return 1;
	if (pthread_join(t, 0))
		return 2;
	return 0;
}
