// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// ORACLE: none
// Implementation-internal test: __c23_gettid is a libc-internal symbol, so
// no external oracle (gcc/glibc) can link this file. The kernel thread id
// of the main thread differs from each child's, and children of the same
// process have distinct ids.
#include <pthread.h>

extern int __c23_gettid(void);

static int main_tid;
static volatile int child_tid;
static volatile int child2_tid;

static void *fn(void *arg) {
	(void)arg;
	child_tid = __c23_gettid();
	return 0;
}

static void *fn2(void *arg) {
	(void)arg;
	child2_tid = __c23_gettid();
	return 0;
}

int main(void) {
	main_tid = __c23_gettid();
	if (main_tid <= 0)
		return 1;
	pthread_t t1, t2;
	if (pthread_create(&t1, 0, fn, 0))
		return 2;
	if (pthread_join(t1, 0))
		return 3;
	if (child_tid <= 0 || child_tid == main_tid)
		return 4;
	if (pthread_create(&t2, 0, fn2, 0))
		return 5;
	if (pthread_join(t2, 0))
		return 6;
	if (child2_tid <= 0 || child2_tid == main_tid || child2_tid == child_tid)
		return 7;
	return 0;
}
