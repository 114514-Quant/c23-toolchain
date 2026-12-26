/* sigsuspend.c — sigsuspend(). lean-c23 PH2-POSIX-PROC.
 *
 * Atomically replaces the thread's signal mask with *mask and sleeps until a
 * signal is delivered; the kernel always returns -EINTR, so the C function
 * always returns -1 with errno == EINTR (POSIX: "always returns -1").
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include "../internal/syscall.h"

int sigsuspend(const sigset_t *mask)
{
	return __syscall_ret(__syscall2(SYS_rt_sigsuspend, (long)mask, 8));
}
