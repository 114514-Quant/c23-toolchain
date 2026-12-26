/* sigpending.c — sigpending(). lean-c23 PH2-POSIX-PROC.
 *
 * Thin wrapper over SYS_rt_sigpending with the kernel's 8-byte sigsetsize;
 * a NULL set faults in the kernel and surfaces as EFAULT, as in glibc.
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include "../internal/syscall.h"

int sigpending(sigset_t *set)
{
	return __syscall_ret(__syscall2(SYS_rt_sigpending, (long)set, 8));
}
