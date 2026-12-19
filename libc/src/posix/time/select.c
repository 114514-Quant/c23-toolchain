#define _DEFAULT_SOURCE 1
/* select.c — <sys/select.h>: select() and pselect().
 * lean-c23 PH2-POSIX-TIME (task PH2-POSIX-TIME).
 *
 * Both are direct system calls: the fd_set layout of <sys/select.h> is the
 * kernel layout, so the sets are passed through unchanged.  select uses the
 * old SYS_select entry point (its struct timeval timeout is updated in place
 * with the remaining time); pselect uses SYS_pselect6 with a
 * { sigset pointer, sigset byte length } pair — the kernel requires the
 * 8-byte x86-64 kernel sigset size.
 */
#include <sys/select.h>
#include <stddef.h>
#include "../../internal/syscall.h"

int select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
           struct timeval *timeout)
{
	return __syscall_ret(__syscall5(SYS_select, nfds, (long)readfds,
	                                (long)writefds, (long)exceptfds,
	                                (long)timeout));
}

int pselect(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
            const struct timespec *timeout, const void *sigmask)
{
	struct { const void *ss; size_t ss_len; } arg;

	arg.ss = sigmask;
	arg.ss_len = 8;               /* kernel sigset size on x86-64 */
	return (int)__syscall_ret(__syscall6(SYS_pselect6, nfds, (long)readfds,
	                                      (long)writefds, (long)exceptfds,
	                                      (long)timeout, (long)&arg));
}
