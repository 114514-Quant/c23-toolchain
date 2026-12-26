/* fork.c — fork(). lean-c23 PH2-POSIX-PROC.
 *
 * The declaration belongs to <unistd.h> (W1 scope); the definition lives
 * here because the phase-2 process tests link against it and system()
 * shares the process-creation path. A thin wrapper over SYS_fork: on
 * success the parent gets the child's pid, the child gets 0; on failure
 * -1 with errno from __syscall_ret.
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include "../../internal/syscall.h"

pid_t fork(void)
{
	return (pid_t)__syscall_ret(__syscall0(SYS_fork));
}
