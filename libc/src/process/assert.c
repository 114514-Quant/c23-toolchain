/* assert.c — __assert_fail, the runtime behind the assert macro. lean-c23
 * W2-LIBC-START.
 *
 * Prints "file:line: function: assertion `expr' failed" to stderr (the format
 * fixed by include/assert.h) and terminates through abort(). stdio is not
 * available here, so the message is written with SYS_write directly.
 */
#include <assert.h>
#include <stdlib.h>
#include "../internal/syscall.h"

static size_t c23_strlen(const char *s)
{
	size_t n = 0;

	while (s[n] != '\0')
		n++;
	return n;
}

static void write_all(const char *s)
{
	size_t len = c23_strlen(s);
	const char *p = s;

	while (len > 0) {
		long r = __syscall_ret(__syscall3(SYS_write, 2, (long)p, (long)len));
		if (r < 0)
			return; /* stderr gone; nothing else to do */
		p += r;
		len -= (size_t)r;
	}
}

static void write_uint(unsigned int v)
{
	/* digits are filled from the end into one NUL-terminated buffer
	 * (UINT_MAX has 10 digits); write_all() needs a string, never the
	 * address of a lone char (FIX-P2-MAN47) */
	char tmp[11];
	int i = (int)sizeof tmp - 1;

	tmp[i] = '\0';
	do {
		tmp[--i] = (char)('0' + v % 10);
		v /= 10;
	} while (v != 0);
	write_all(&tmp[i]);
}

_Noreturn void __assert_fail(const char *expr, const char *file, unsigned int line,
                             const char *func)
{
	write_all(file);
	write_all(":");
	write_uint(line);
	write_all(": ");
	write_all(func != 0 ? func : "?");
	write_all(": assertion `");
	write_all(expr != 0 ? expr : "?");
	write_all("' failed\n");
	abort();
}
