/* cond.c — pthread condition variables (PH2-PTHREAD-SYNC).
 *
 * Object layout (pthread_cond_t is `int __i[12]`, all-zero = default state):
 *   __i[0]  futex word: a sequence counter bumped by every signal/broadcast
 *   __i[1..11]  unused (kept zero)
 *
 * A waiter records the sequence it saw while still holding the mutex,
 * releases the mutex and sleeps on the recorded value; pthread_cond_signal
 * bumps the counter and wakes one sleeper, pthread_cond_broadcast bumps it
 * and wakes all.  Because FUTEX_WAIT only sleeps when the word still holds
 * the recorded value, a signal that lands between the waiter's unlock and
 * its sleep is never lost.
 */
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include "../../internal/atomic.h"
#include "../../internal/thread.h"

/* The kernel's ETIMEDOUT (the locked <errno.h> spells it differently). */
#define KERN_ETIMEDOUT 110

int pthread_cond_init(pthread_cond_t *restrict c, const pthread_condattr_t *restrict attr)
{
	(void)attr;
	if (!c)
		return EINVAL;
	for (int i = 0; i < 12; i++)
		c->__i[i] = 0;
	return 0;
}

int pthread_cond_destroy(pthread_cond_t *c)
{
	(void)c;
	return 0;
}

int pthread_condattr_init(pthread_condattr_t *attr)
{
	if (!attr)
		return EINVAL;
	attr->__i = 0;
	return 0;
}

int pthread_condattr_destroy(pthread_condattr_t *attr)
{
	(void)attr;
	return 0;
}

int pthread_cond_wait(pthread_cond_t *restrict c, pthread_mutex_t *restrict m)
{
	int seq = __a_load(&c->__i[0]);
	pthread_mutex_unlock(m);
	for (;;) {
		if (__a_load(&c->__i[0]) != seq)
			break;
		__futex_wait(&c->__i[0], seq, 0);
	}
	return pthread_mutex_lock(m);
}

int pthread_cond_timedwait(pthread_cond_t *restrict c, pthread_mutex_t *restrict m,
			   const struct timespec *restrict abstime)
{
	if (!abstime || abstime->tv_nsec < 0 || abstime->tv_nsec >= 1000000000L)
		return EINVAL;

	int seq = __a_load(&c->__i[0]);
	pthread_mutex_unlock(m);
	int rc = 0;
	for (;;) {
		if (__a_load(&c->__i[0]) != seq) {
			rc = 0;                 /* signalled */
			break;
		}
		int r = __futex_wait_abs(&c->__i[0], seq, abstime);
		if (r == -KERN_ETIMEDOUT) {
			rc = ETIMEDOUT;
			break;
		}
	}
	int l = pthread_mutex_lock(m);
	return l ? l : rc;
}

int pthread_cond_signal(pthread_cond_t *c)
{
	__a_fetch_add(&c->__i[0], 1);
	__futex_wake(&c->__i[0], 1);
	return 0;
}

int pthread_cond_broadcast(pthread_cond_t *c)
{
	__a_fetch_add(&c->__i[0], 1);
	__futex_wake(&c->__i[0], 0x7fffffff);
	return 0;
}
