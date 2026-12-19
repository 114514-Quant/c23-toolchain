#define _DEFAULT_SOURCE 1
/* poll.c — <poll.h>: poll().
 * lean-c23 (task PH2-POSIX-TIME).
 *
 * SYS_poll takes the pollfd array in the kernel layout, which <poll.h>
 * reproduces exactly, plus the timeout in milliseconds (-1: forever).
 */
#include <poll.h>
#include "../../internal/syscall.h"

int poll(struct pollfd *fds, nfds_t nfds, int timeout)
{
	return __syscall_ret(__syscall3(SYS_poll, (long)fds, (long)nfds,
	                                timeout));
}
