/* wait.c — wait() and waitpid(). lean-c23 PH2-POSIX-PROC.
 *
 * Both are thin wrappers over SYS_wait4: pid -1 waits for any child, and
 * options carry WNOHANG / WUNTRACED / WCONTINUED unchanged. The rusage
 * argument is unused (getrusage is a later phase).
 */
#define _POSIX_C_SOURCE 200809L
#include <sys/wait.h>
#include "../../internal/syscall.h"

pid_t waitpid(pid_t pid, int *status, int options)
{
	return (pid_t)__syscall_ret(__syscall4(SYS_wait4, (long)pid,
	                                       (long)status, (long)options, 0));
}

pid_t wait(int *status)
{
	return waitpid(-1, status, 0);
}
