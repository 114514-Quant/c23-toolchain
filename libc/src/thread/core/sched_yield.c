/* sched_yield.c — yield the processor (PH2-THREADS, ELEC-517).
 *
 * sched_yield() is the sched.h entry of the threads task: a plain
 * sched_yield syscall, which for CLONE_THREAD threads is a no-op unless
 * another thread is runnable.
 */
#include <sched.h>
#include "../../internal/syscall.h"

int sched_yield(void)
{
	return (int)__syscall_ret(__syscall0(SYS_sched_yield));
}
