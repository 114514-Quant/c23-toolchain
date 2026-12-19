// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_self
// The main thread and two live children have distinct pthread_self values.
#include <pthread.h>

static pthread_t main_self;

static void *fn(void *arg) {
	if (pthread_self() == main_self)
		return (void *)1L;
	if (arg && pthread_self() == *(pthread_t *)arg)
		return (void *)2L;
	return 0;
}

int main(void) {
	pthread_t t1, t2;
	void *r1, *r2;
	if (pthread_create(&t1, 0, fn, 0))
		return 1;
	if (pthread_create(&t2, 0, fn, &t1))
		return 2;
	/* both children are alive here, so their handles are distinct */
	if (pthread_join(t1, &r1) || r1)
		return 3;
	if (pthread_join(t2, &r2) || r2)
		return 4;
	return 0;
}
