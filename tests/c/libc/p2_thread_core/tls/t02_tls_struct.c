// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// A thread_local struct with an initializer gets a fresh zero/initialized
// copy in every thread, including ones started after the first.
// MODE: run
// EXIT: 0
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>
#include <stdio.h>

struct buf {
	int head;
	char data[64];
};

static thread_local struct buf b = { .head = 7, .data = "init" };
static thread_local int zeroed;

static void *fn(void *arg) {
	(void)arg;
	if (b.head != 7 || b.data[4] != 0 || zeroed)
		return (void *)1L;
	b.head = 99;
	zeroed = 1;
	return 0;
}

int main(void) {
	for (int i = 0; i < 3; i++) {
		pthread_t t;
		if (pthread_create(&t, 0, fn, 0))
			return 2;
		void *r;
		if (pthread_join(t, &r) || r)
			return 3;
	}
	if (b.head != 7 || zeroed)
		return 4;
	printf("ok\n");
	return 0;
}
