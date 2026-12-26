/* pthread_once.c — dynamic package initialisation (PH2-PTHREAD-CORE).
 *
 * State machine on pthread_once_t (an int): 0 = never run, 1 = running,
 * 2 = done. The transition 0 -> 1 is a compare-and-swap, so exactly one
 * caller wins; the losers futex-wait on the running state until the winner
 * stores 2 and wakes them.
 */
#include <limits.h>
#include <pthread.h>
#include "../../internal/atomic.h"
#include "../../internal/thread.h"

int pthread_once(pthread_once_t *once_control, void (*init_routine)(void))
{
	if (__a_load(once_control) == 2)
		return 0;
	for (;;) {
		if (__a_cas(once_control, 0, 1) == 0) {
			init_routine();
			__a_store(once_control, 2);
			__futex_wake(once_control, INT_MAX);
			return 0;
		}
		/* Someone else is running it (state 1) or already ran it (2). */
		while (__a_load(once_control) == 1)
			__futex_wait(once_control, 1, 0);
		if (__a_load(once_control) == 2)
			return 0;
	}
}
