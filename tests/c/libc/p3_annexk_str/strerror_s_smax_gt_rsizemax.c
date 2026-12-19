// FEATURES: libc.string.strerror_s
// ORACLE: none
/* K.3.7.4.4.1: smax greater than RSIZE_MAX is a violation; returns ERANGE */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <stdint.h>
static int hcount;
static errno_t herr;
static void *hptr;

static void chandler(const char *restrict msg, void *restrict ptr, errno_t error)
{
	(void)msg;
	hcount++;
	hptr = ptr;
	herr = error;
}

int main(void) {
	char buf[8];
	errno_t r;

	set_constraint_handler_s(chandler);
	r = strerror_s(buf, (rsize_t)RSIZE_MAX + 1, 0);
	if (r != ERANGE) return 1;
	if (hcount != 1) return 2;
	return 0;
}
