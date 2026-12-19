/* ioctl.c — ioctl(). lean-c23 phase 2 (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * ioctl() is variadic; the third argument, when the caller supplied one, is
 * forwarded to the kernel unchanged (SYS_ioctl 16). Callers that take no
 * third argument must pass (void *)0 or a dummy, as with every other libc:
 * reading a missing variadic argument is undefined behavior, so the tests
 * always pass one.
 */
#include <sys/ioctl.h>
#include <stdarg.h>
#include "../../internal/syscall.h"

int ioctl(int fd, int request, ...)
{
	va_list ap;
	unsigned long arg;

	va_start(ap, request);
	arg = va_arg(ap, unsigned long);
	va_end(ap);

	return __syscall_ret(__syscall3(SYS_ioctl, fd, request, (long)arg));
}
