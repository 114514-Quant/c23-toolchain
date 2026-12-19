/* c11_threads.c — C11 <threads.h> thread management (PH2-PTHREAD-SYNC).
 *
 * thrd_t is pthread_t (the TCB address), so thrd_* maps straight onto the
 * pthread core of libc/src/thread/core/.  The start routine needs a
 * trampoline because thrd_start_t returns int while pthread start
 * routines return void *; the two words live in a small static slot pool
 * (the libc malloc is not thread-safe yet) whose slot is claimed with a
 * compare-and-swap on the function-pointer word and released by the
 * started thread before it calls the user function.
 */
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdlib.h>
#include <threads.h>
#include <time.h>
#include "../../internal/syscall.h"
#include "../../internal/atomic.h"

struct c11_slot {
	void (*fn)(void *);   /* actually thrd_start_t, kept untyped for the CAS */
	void *arg;
};

static struct c11_slot c11_slots[64];

static void *c11_start(void *p)
{
	struct c11_slot *s = p;
	thrd_start_t fn = (thrd_start_t)s->fn;
	void *arg = s->arg;
	s->fn = 0;                      /* release the slot for reuse */
	int r = fn(arg);
	return (void *)(intptr_t)r;
}

int thrd_create(thrd_t *thr, thrd_start_t func, void *arg)
{
	if (!thr || !func)
		return thrd_error;
	for (int i = 0; i < (int)(sizeof c11_slots / sizeof c11_slots[0]); i++) {
		struct c11_slot *s = &c11_slots[i];
		if (__a_cas_l((volatile long *)&s->fn, 0, (long)(uintptr_t)func) != 0)
			continue;
		s->arg = arg;
		int r = pthread_create(thr, 0, c11_start, s);
		if (r != 0) {
			s->fn = 0;
			return thrd_error;
		}
		return thrd_success;
	}
	return thrd_nomem;
}

thrd_t thrd_current(void)
{
	return pthread_self();
}

int thrd_equal(thrd_t t0, thrd_t t1)
{
	return pthread_equal(t0, t1);
}

int thrd_detach(thrd_t t)
{
	return pthread_detach(t) == 0 ? thrd_success : thrd_error;
}

void thrd_exit(int res)
{
	pthread_exit((void *)(intptr_t)res);
}

int thrd_join(thrd_t t, int *res)
{
	void *retval = 0;
	if (pthread_join(t, &retval) != 0)
		return thrd_error;
	if (res)
		*res = (int)(intptr_t)retval;
	return thrd_success;
}

int thrd_sleep(const struct timespec *duration, struct timespec *remaining)
{
	/* nanosleep: 0 = slept fully, -EINTR = interrupted (remaining stored) */
	long r = __syscall2(SYS_nanosleep, (long)duration, (long)remaining);
	if (r == 0)
		return 0;
	if (r == -EINTR)
		return -1;
	return -2;                      /* other failures: C23 7.29.6.1 — value < -1 */
}

void thrd_yield(void)
{
	sched_yield();
}

void call_once(once_flag *flag, void (*func)(void))
{
	pthread_once(flag, func);
}
