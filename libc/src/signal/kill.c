/* kill.c — kill(). lean-c23 PH2-POSIX-PROC.
 *
 * SYS_kill delivers sig to the process (or process group) pid; signal 0
 * checks for existence without delivering anything.
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include "../internal/syscall.h"

int kill(pid_t pid, int sig)
{
	return __syscall_ret(__syscall2(SYS_kill, pid, sig));
}
