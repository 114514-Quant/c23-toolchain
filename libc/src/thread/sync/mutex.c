/* mutex.c — pthread mutexes, three kinds (PH2-PTHREAD-SYNC).
 *
 * Object layout (pthread_mutex_t is `int __i[10]`, all-zero = default state,
 * i.e. an unlocked PTHREAD_MUTEX_NORMAL mutex):
 *   __i[0]  state: 0 = unlocked, 1 = locked (the futex word)
 *   __i[1]  kind:  PTHREAD_MUTEX_NORMAL / _RECURSIVE / _ERRORCHECK
 *   __i[2]  owner tid (recursive and error-checking kinds only)
 *   __i[3]  recursion count (recursive kind)
 *   __i[4]  waiters sleeping in the kernel (approximate; only decides
 *           whether unlock issues a FUTEX_WAKE, so a stale value is safe)
 *
 * The state word is changed with the atomic primitives of
 * libc/src/internal/atomic.h and slept on with the futex helpers of
 * libc/src/internal/thread.h; timed variants use the absolute
 * CLOCK_REALTIME deadline helper __futex_wait_abs().
 */
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include "../../internal/atomic.h"
#include "../../internal/thread.h"

/* The kernel's ETIMEDOUT (futex results come back as -errno with the kernel
 * numbering; the locked <errno.h> spells ETIMEDOUT differently). */
#define KERN_ETIMEDOUT 110

static int valid_kind(int kind)
{
	return kind == PTHREAD_MUTEX_NORMAL || kind == PTHREAD_MUTEX_RECURSIVE ||
	       kind == PTHREAD_MUTEX_ERRORCHECK;
}

int pthread_mutexattr_init(pthread_mutexattr_t *attr)
{
	if (!attr)
		return EINVAL;
	attr->__i = PTHREAD_MUTEX_NORMAL;
	return 0;
}

int pthread_mutexattr_destroy(pthread_mutexattr_t *attr)
{
	(void)attr;
	return 0;
}

int pthread_mutexattr_settype(pthread_mutexattr_t *attr, int type)
{
	if (!attr || !valid_kind(type))
		return EINVAL;
	attr->__i = type;
	return 0;
}

int pthread_mutexattr_gettype(const pthread_mutexattr_t *restrict attr, int *restrict type)
{
	if (!attr || !type)
		return EINVAL;
	*type = attr->__i;
	return 0;
}

int pthread_mutex_init(pthread_mutex_t *restrict m, const pthread_mutexattr_t *restrict attr)
{
	if (!m)
		return EINVAL;
	int kind = attr ? attr->__i : (int)PTHREAD_MUTEX_NORMAL;
	if (!valid_kind(kind))
		return EINVAL;
	for (int i = 0; i < 10; i++)
		m->__i[i] = 0;
	m->__i[1] = kind;
	return 0;
}

int pthread_mutex_destroy(pthread_mutex_t *m)
{
	(void)m;
	return 0;
}

/* Take the state word 0 -> 1, blocking until it is free. */
static void state_lock(volatile int *s, volatile int *waiters)
{
	if (__a_cas(s, 0, 1) == 0)
		return;
	__a_fetch_add(waiters, 1);
	while (__a_cas(s, 0, 1))
		__futex_wait(s, 1, 0);
	__a_fetch_add(waiters, -1);
}

static void state_unlock(volatile int *s, volatile int *waiters)
{
	__a_store(s, 0);
	if (__a_load(waiters))
		__futex_wake(s, 1);
}

int pthread_mutex_lock(pthread_mutex_t *m)
{
	int kind = m->__i[1];
	unsigned self = (unsigned)__c23_gettid();

	if (kind == PTHREAD_MUTEX_RECURSIVE) {
		if (m->__i[2] == (int)self) {
			m->__i[3]++;
			return 0;
		}
	} else if (kind == PTHREAD_MUTEX_ERRORCHECK) {
		if (m->__i[0] != 0 && m->__i[2] == (int)__c23_gettid())
			return EDEADLK;
	}

	state_lock(&m->__i[0], &m->__i[4]);
	if (kind != PTHREAD_MUTEX_NORMAL) {
		m->__i[2] = (int)self;
		m->__i[3] = 1;
	}
	return 0;
}

int pthread_mutex_trylock(pthread_mutex_t *m)
{
	int kind = m->__i[1];
	unsigned self = (unsigned)__c23_gettid();

	if (kind == PTHREAD_MUTEX_RECURSIVE && m->__i[2] == (int)self) {
		m->__i[3]++;
		return 0;
	}
	if (__a_cas(&m->__i[0], 0, 1) != 0)
		return EBUSY;
	if (kind != PTHREAD_MUTEX_NORMAL) {
		m->__i[2] = (int)self;
		m->__i[3] = 1;
	}
	return 0;
}

int pthread_mutex_unlock(pthread_mutex_t *m)
{
	int kind = m->__i[1];

	if (kind == PTHREAD_MUTEX_RECURSIVE) {
		if (m->__i[2] != (int)__c23_gettid())
			return EPERM;
		if (--m->__i[3] > 0)
			return 0;
		m->__i[2] = 0;
	} else if (kind == PTHREAD_MUTEX_ERRORCHECK) {
		if (m->__i[2] != (int)__c23_gettid())
			return EPERM;
		m->__i[2] = 0;
	}
	state_unlock(&m->__i[0], &m->__i[4]);
	return 0;
}

/* Take the state word 0 -> 1 with an absolute CLOCK_REALTIME deadline.
 * Returns 0, or ETIMEDOUT once the deadline passed. */
static int state_lock_timed(volatile int *s, volatile int *waiters,
			    const struct timespec *abstime)
{
	if (__a_cas(s, 0, 1) == 0)
		return 0;
	__a_fetch_add(waiters, 1);
	int rc = 0;
	while (__a_cas(s, 0, 1)) {
		int r = __futex_wait_abs(s, 1, abstime);
		if (r == -KERN_ETIMEDOUT) {
			rc = ETIMEDOUT;
			break;
		}
		/* woken, value changed or spurious (EINTR included): retry */
	}
	__a_fetch_add(waiters, -1);
	return rc;
}

int pthread_mutex_timedlock(pthread_mutex_t *restrict m, const struct timespec *restrict abstime)
{
	if (!abstime || abstime->tv_nsec < 0 || abstime->tv_nsec >= 1000000000L)
		return EINVAL;

	int kind = m->__i[1];
	unsigned self = (unsigned)__c23_gettid();

	if (kind == PTHREAD_MUTEX_RECURSIVE) {
		if (m->__i[2] == (int)self) {
			m->__i[3]++;
			return 0;
		}
	} else if (kind == PTHREAD_MUTEX_ERRORCHECK) {
		if (m->__i[0] != 0 && m->__i[2] == (int)self)
			return EDEADLK;
	}

	int r = state_lock_timed(&m->__i[0], &m->__i[4], abstime);
	if (r != 0)
		return r;
	if (kind != PTHREAD_MUTEX_NORMAL) {
		m->__i[2] = (int)self;
		m->__i[3] = 1;
	}
	return 0;
}
