// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// A pointer to a struct is passed through pthread_create and read in the
// child.
#include <pthread.h>

struct task {
	int a;
	int b;
	int sum;
};

static void *fn(void *arg) {
	struct task *t = arg;
	t->sum = t->a + t->b;
	return 0;
}

int main(void) {
	struct task t = {20, 22, 0};
	pthread_t th;
	if (pthread_create(&th, 0, fn, &t))
		return 1;
	if (pthread_join(th, 0))
		return 2;
	if (t.sum != 42)
		return 3;
	return 0;
}
