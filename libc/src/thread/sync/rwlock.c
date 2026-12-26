/* rwlock.c — pthread read/write locks (PH2-PTHREAD-SYNC).
 *
 * Object layout (pthread_rwlock_t is `int __i[14]`, all-zero = default
 * state, i.e. an unlocked rwlock):
 *   __i[0]  state: -1 = write-locked, 0 = free, > 0 = reader count
 *   __i[1]  writers waiting (writer preference: readers block while > 0)
 *   __i[2]  writer owner tid (0 = no writer; set while write-locked, so a
 *           recursive rdlock by the writer can be reported as EDEADLK)
 *   __i[3]  wake sequence — the futex word
 *
 * Waiters never sleep on the state word itself: the state can return to a
 * value a sleeper already saw (0 after a writer round trip), which would
 * strand a sleeper whose wakeup had already fired.  Instead every
 * transition that can end a wait bumps the wake sequence, and a waiter
 * samples the sequence BEFORE re-checking the blocking condition and sleeps
 * on that sample — a bump that lands before the sleep turns the futex_wait
 * into an immediate EAGAIN retry, so no wakeup is ever lost.
 */
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include "../../internal/atomic.h"
#include "../../internal/thread.h"

#define WAKE_ALL 0x7fffffff

int pthread_rwlock_init(pthread_rwlock_t *restrict rw, const pthread_rwlockattr_t *restrict attr)
{
	(void)attr;
	if (!rw)
		return EINVAL;
	for (int i = 0; i < 14; i++)
		rw->__i[i] = 0;
	return 0;
}

int pthread_rwlock_destroy(pthread_rwlock_t *rw)
{
	(void)rw;
	return 0;
}

int pthread_rwlock_rdlock(pthread_rwlock_t *rw)
{
	for (;;) {
		/* a read lock on a write lock the caller itself holds can
		 * never succeed: report it instead of blocking forever */
		if (__a_load(&rw->__i[0]) == -1 && __a_load(&rw->__i[2]) == (int)__c23_gettid())
			return EDEADLK;
		int w = __a_load(&rw->__i[3]);
		int s = __a_load(&rw->__i[0]);
		if (s >= 0 && __a_load(&rw->__i[1]) == 0) {
			if (__a_cas(&rw->__i[0], s, s + 1) == s)
				return 0;
			/* the CAS lost to another thread that changed the state
			 * after the load (usually a concurrent reader).  Re-check
			 * instead of sleeping: the lock may still be readable, and
			 * no pending transition would bump the wake sequence, so
			 * a sleep here could last until every reader is gone
			 * (FIX-P2-MAN94). */
			continue;
		}
		__futex_wait(&rw->__i[3], w, 0);
	}
}

int pthread_rwlock_tryrdlock(pthread_rwlock_t *rw)
{
	/* POSIX: EBUSY whenever the write lock is held — even by the caller
	 * itself (glibc 2.39 agrees); only the blocking rdlock reports EDEADLK */
	/* a CAS lost to a concurrent reader is not "busy": retry while no
	 * writer holds or waits for the lock (FIX-P2-MAN94) */
	for (;;) {
		int s = __a_load(&rw->__i[0]);
		if (s < 0 || __a_load(&rw->__i[1]) != 0)
			return EBUSY;
		if (__a_cas(&rw->__i[0], s, s + 1) == s)
			return 0;
	}
}

int pthread_rwlock_wrlock(pthread_rwlock_t *rw)
{
	__a_fetch_add(&rw->__i[1], 1);
	for (;;) {
		int w = __a_load(&rw->__i[3]);
		if (__a_cas(&rw->__i[0], 0, -1) == 0) {
			rw->__i[2] = (int)__c23_gettid();
			__a_fetch_add(&rw->__i[1], -1);
			return 0;
		}
		__futex_wait(&rw->__i[3], w, 0);
	}
}

int pthread_rwlock_trywrlock(pthread_rwlock_t *rw)
{
	if (__a_cas(&rw->__i[0], 0, -1) == 0) {
		rw->__i[2] = (int)__c23_gettid();
		return 0;
	}
	return EBUSY;
}

int pthread_rwlock_unlock(pthread_rwlock_t *rw)
{
	int s = __a_load(&rw->__i[0]);
	if (s == -1) {
		rw->__i[2] = 0;
		__a_store(&rw->__i[0], 0);
		__a_fetch_add(&rw->__i[3], 1);
		__futex_wake(&rw->__i[3], WAKE_ALL);
	} else if (s > 0) {
		if (__a_fetch_add(&rw->__i[0], -1) == 1) {
			__a_fetch_add(&rw->__i[3], 1);
			__futex_wake(&rw->__i[3], WAKE_ALL);
		}
	}
	return 0;
}
