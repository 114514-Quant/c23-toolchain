/* sem.c — POSIX unnamed semaphores (PH2-PTHREAD-SYNC).
 *
 * sem_t is `int __i[8]`, all-zero = a semaphore with value 0:
 *   __i[0]  the value (the futex word)
 *   __i[1]  unused
 *
 * sem_wait blocks while the value is zero; sem_post increments it and wakes
 * one waiter.  A waiter always sleeps on 0, the value its
 * failed check observed: FUTEX_WAIT only sleeps when the futex word still
 * holds that value, so a post that lands between the check and the sleep
 * either changes the word (the futex call returns EAGAIN and the loop
 * retries) or has already woken a queued waiter — a wakeup is never lost.
*/
#include <errno.h>
#include <semaphore.h>
#include <stddef.h>
#include "../../internal/atomic.h"
#include "../../internal/thread.h"

/* The kernel's ETIMEDOUT (the locked <errno.h> spells it differently). */
#define KERN_ETIMEDOUT 110

int sem_init(sem_t *sem, int pshared, unsigned int value)
{
	if (!sem || value > (unsigned int)0x7fffffff) {
		errno = EINVAL;
		return -1;
	}
	/* Process-shared semaphores would need shared futexes; unnamed
	 * private semaphores are what the tests and this libc use. */
	(void)pshared;
	sem->__i[0] = (int)value;
	sem->__i[1] = 0;
	return 0;
}

int sem_destroy(sem_t *sem)
{
	(void)sem;
	return 0;
}

int sem_post(sem_t *sem)
{
	__a_fetch_add(&sem->__i[0], 1);
	__futex_wake(&sem->__i[0], 1);
	return 0;
}

int sem_getvalue(sem_t *restrict sem, int *restrict sval)
{
	if (!sem || !sval)
		return -1;
	*sval = __a_load(&sem->__i[0]);
	return 0;
}

int sem_trywait(sem_t *sem)
{
	for (;;) {
		int v = __a_load(&sem->__i[0]);
		if (v <= 0) {
			errno = EAGAIN;
			return -1;
		}
		if (__a_cas(&sem->__i[0], v, v - 1) == v)
			return 0;
	}
}

int sem_wait(sem_t *sem)
{
	for (;;) {
		int v = __a_load(&sem->__i[0]);
		if (v > 0 && __a_cas(&sem->__i[0], v, v - 1) == v)
			return 0;
		/* empty: sleep while the value is still the 0 the check saw.
		 * Re-loading here would race with a post that lands before
		 * the syscall: the waiter would queue on the already-posted
		 * value and sleep through its wakeup. */
		__futex_wait(&sem->__i[0], 0, 0);
	}
}

int sem_timedwait(sem_t *restrict sem, const struct timespec *restrict abstime)
{
	if (!abstime || abstime->tv_nsec < 0 || abstime->tv_nsec >= 1000000000L) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		int v = __a_load(&sem->__i[0]);
		if (v > 0 && __a_cas(&sem->__i[0], v, v - 1) == v)
			return 0;
		int r = __futex_wait_abs(&sem->__i[0], 0, abstime);
		if (r == -KERN_ETIMEDOUT) {
			errno = ETIMEDOUT;
			return -1;
		}
	}
}
