/* dprintf.c — POSIX formatted output to a file descriptor.
 * lean-c23 phase 2 (ELEC-522).
 *
 * dprintf()/vdprintf() format through the shared __c23_vformat() engine
 * (the same one vfprintf() uses) and write the bytes straight to the
 * descriptor with write(2), looping over partial writes.
 */

#define _DEFAULT_SOURCE /* dprintf()/vdprintf() declarations via <stdio.h> */

#include <stdio.h>
#include <stdarg.h>
#include <errno.h>
#include "../../internal/stdio_impl.h"
#include "../../internal/syscall.h"

struct dprintf_sink {
	int fd;
	size_t written;
	int failed;
};

static void dprintf_out(void *ctx, const char *s, size_t n)
{
	struct dprintf_sink *d = ctx;

	while (n > 0) {
		long r = __syscall3(SYS_write, (long)d->fd, (long)s, (long)n);
		if (__syscall_ret(r) < 0) {
			d->failed = 1;
			return;
		}
		d->written += (size_t)r;
		s += (size_t)r;
		n -= (size_t)r;
	}
}

int vdprintf(int fd, const char *restrict format, va_list ap)
{
	struct dprintf_sink d = { fd, 0, 0 };

	__c23_vformat(dprintf_out, &d, format, ap);
	if (d.failed) {
		errno = EIO;
		return -1;
	}
	return (int)d.written;
}

int dprintf(int fd, const char *restrict format, ...)
{
	va_list ap;
	va_start(ap, format);
	int r = vdprintf(fd, format, ap);
	va_end(ap);
	return r;
}
