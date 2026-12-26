/* sigprocmask.c — sigprocmask(). lean-c23 PH2-POSIX-PROC.
 *
 * Thin wrapper over SYS_rt_sigprocmask with the kernel's 8-byte sigsetsize;
 * how is SIG_BLOCK / SIG_UNBLOCK / SIG_SETMASK unchanged.
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include "../internal/syscall.h"

int sigprocmask(int how, const sigset_t *restrict set, sigset_t *restrict old)
{
	return __syscall_ret(__syscall4(SYS_rt_sigprocmask, how, (long)set,
	                                (long)old, 8));
}
