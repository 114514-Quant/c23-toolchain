/* spin.c — pthread spin locks (PH2-PTHREAD-SYNC).
 *
 * pthread_spinlock_t is a single int: 0 = unlocked, 1 = locked.  The lock
 * path exchanges the word and, while it is taken, spins on a plain load
 * with the pause hint (__a_spin) before retrying the exchange, so queued
 * cores do not hammer the cache line.
 */
#include <stddef.h>
#include <errno.h>
#include <pthread.h>
#include "../../internal/atomic.h"

int pthread_spin_init(pthread_spinlock_t *lock, int pshared)
{
	if (!lock || (pshared != 0 && pshared != 1))
		return EINVAL;
	*lock = 0;
	return 0;
}

int pthread_spin_destroy(pthread_spinlock_t *lock)
{
	(void)lock;
	return 0;
}

int pthread_spin_lock(pthread_spinlock_t *lock)
{
	while (__a_swap((volatile int *)lock, 1)) {
		while (__a_load((volatile int *)lock))
			__a_spin();
	}
	return 0;
}

int pthread_spin_trylock(pthread_spinlock_t *lock)
{
	return __a_swap((volatile int *)lock, 1) ? EBUSY : 0;
}

int pthread_spin_unlock(pthread_spinlock_t *lock)
{
	__a_store((volatile int *)lock, 0);
	return 0;
}
