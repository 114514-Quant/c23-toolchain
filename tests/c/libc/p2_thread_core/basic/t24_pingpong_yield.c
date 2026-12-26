// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join libc.sched.sched_yield
// Two threads ping-pong through volatile flags, yielding while they wait.
#include <pthread.h>
#include <sched.h>

static volatile int turn;
static volatile int done;

static void *even_fn(void *arg) {
	(void)arg;
	for (int i = 0; i < 100; i += 2) {
		while (turn != i)
			sched_yield();
		turn = i + 1;
	}
	return 0;
}

static void *odd_fn(void *arg) {
	(void)arg;
	for (int i = 1; i < 100; i += 2) {
		while (turn != i)
			sched_yield();
		if (i == 99)
			done = 1;
		turn = i + 1;
	}
	return 0;
}

int main(void) {
	pthread_t a, b;
	if (pthread_create(&a, 0, even_fn, 0))
		return 1;
	if (pthread_create(&b, 0, odd_fn, 0))
		return 2;
	if (pthread_join(a, 0) || pthread_join(b, 0))
		return 3;
	if (!done)
		return 4;
	return 0;
}
