/* mktemp.c — POSIX temporary-file creation: mkstemp() and mkdtemp().
 * lean-c23 phase 2 (ELEC-522).
 *
 * The trailing "XXXXXX" of the template is replaced with a unique suffix
 * drawn from the 62-character glibc alphabet, seeded from the clock and
 * pid.  mkstemp() creates the file with O_EXCL (mode 0600) and returns the
 * open descriptor; mkdtemp() creates the directory (mode 0700) and returns
 * the template.  After ~100 collisions the call fails with EEXIST, like
 * glibc.
 */

#define _DEFAULT_SOURCE /* mkstemp()/mkdtemp() declarations via <stdlib.h> */

#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "../../internal/syscall.h"

/* Linux x86-64 open(2)/mkdir(2) constants (no <fcntl.h> in the headers). */
#define O_RDWR 2
#define O_CREAT 0100
#define O_EXCL 0200

static const char MKTEMP_CHARS[62] =
	"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

static unsigned mktemp_state;
static int mktemp_seeded;

static unsigned mktemp_next(void)
{
	/* 32-bit LCG, low bits discarded by the base-62 division chain */
	mktemp_state = mktemp_state * 1103515245u + 12345u;
	return mktemp_state >> 8;
}

static int mktemp_seed(void)
{
	if (mktemp_seeded)
		return 0;
	long tv[2] = { 0, 0 };
	__syscall2(SYS_gettimeofday, (long)tv, 0);
	long pid = __syscall0(SYS_getpid);
	mktemp_state = (unsigned)tv[0] * 1000003u ^ (unsigned)tv[1] * 31u ^
		       (unsigned)pid * 2654435761u ^ 0x9e3779b9u;
	if (mktemp_state == 0)
		mktemp_state = 1;
	mktemp_seeded = 1;
	return 0;
}

static int mktemp_common(char *t, int isdir)
{
	size_t len = strlen(t);
	if (len < 6 || memcmp(t + len - 6, "XXXXXX", 6) != 0) {
		errno = EINVAL;
		return -1;
	}
	mktemp_seed();

	for (int attempt = 0; attempt < 100; attempt++) {
		unsigned v = mktemp_next();
		for (int i = 0; i < 6; i++) {
			t[len - 6 + i] = MKTEMP_CHARS[v % 62];
			v /= 62;
		}
		if (isdir) {
			long r = __syscall3(SYS_mkdir, (long)t, 0700L, 0);
			if (r == 0)
				return 0;
			if (errno != EEXIST)
				return -1;
		} else {
			long fd = __syscall4(SYS_open, (long)t,
					     O_RDWR | O_CREAT | O_EXCL,
					     0600L, 0);
			if (fd >= 0)
				return (int)fd;
			if (errno != EEXIST)
				return -1;
		}
	}
	errno = EEXIST;
	return -1;
}

int mkstemp(char *t)
{
	return mktemp_common(t, 0);
}

char *mkdtemp(char *t)
{
	return mktemp_common(t, 1) == 0 ? t : NULL;
}
