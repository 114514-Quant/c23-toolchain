/* barrier.c — pthread barriers (PH2-PTHREAD-SYNC).
 *
 * Object layout (pthread_barrier_t is `int __i[8]`, all-zero = default
 * state; pthread_barrier_init must be called before use):
 *   __i[0]  limit (the count pthread_barrier_init was given)
 *   __i[1]  packed round/arrived word: (round << 20) | arrived
 *
 * arrived and round live in ONE word so the last thread's reset-and-bump
 * is a single compare-and-swap: a thread that claims the word with
 * arrived == limit-1 swaps in the next round with arrived back at zero and
 * wakes every sleeper; the others install arrived+1 and then sleep until
 * the round field moves.  Waiting on the round (not the raw word) keeps a
 * thread that was preempted before it could count itself from sleeping
 * through the wake of a round it had already missed.
 */
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include "../../internal/atomic.h"
#include "../../internal/thread.h"

#define BAR_ARRIVED_MASK 0xfffffu

int pthread_barrier_init(pthread_barrier_t *restrict b, const pthread_barrierattr_t *restrict attr,
			 unsigned count)
{
	(void)attr;
	if (!b || count == 0)
		return EINVAL;
	for (int i = 0; i < 8; i++)
		b->__i[i] = 0;
	b->__i[0] = (int)count;
	return 0;
}

int pthread_barrier_wait(pthread_barrier_t *b)
{
	if (!b || b->__i[0] <= 0)
		return EINVAL;
	unsigned w = (unsigned)__a_load(&b->__i[1]);
	unsigned nw;
	int last;
	for (;;) {
		unsigned arrived = w & BAR_ARRIVED_MASK;
		if (arrived + 1 == (unsigned)b->__i[0]) {
			nw = (w + (1u << 20)) & ~BAR_ARRIVED_MASK;
			last = 1;
		} else {
			nw = w + 1;
			last = 0;
		}
		if (__a_cas(&b->__i[1], (int)w, (int)nw) == (int)w)
			break;
		w = (unsigned)__a_load(&b->__i[1]);
	}
	if (last) {
		__futex_wake(&b->__i[1], 0x7fffffff);
		return PTHREAD_BARRIER_SERIAL_THREAD;
	}
	unsigned rnd = nw >> 20;
	for (;;) {
		/* ONE load per iteration: test and sleep on the same sample.
		 * Re-loading for the futex value races with the last arriver's
		 * round bump: the second load can already see the next round,
		 * and the waiter would then sleep on that value through the only
		 * wakeup this round will ever get (FIX-P2-MAN46). */
		unsigned cur = (unsigned)__a_load(&b->__i[1]);
		if ((cur >> 20) != rnd)
			break;
		__futex_wait(&b->__i[1], (int)cur, 0);
	}
	return 0;
}

int pthread_barrier_destroy(pthread_barrier_t *b)
{
	(void)b;
	return 0;
}
