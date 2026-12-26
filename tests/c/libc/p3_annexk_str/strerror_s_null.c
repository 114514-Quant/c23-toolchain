// FEATURES: libc.string.strerror_s
// ORACLE: none
/* K.3.7.4.4.1: a null s is a runtime-constraint violation; returns EINVAL */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>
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
	errno_t r;

	set_constraint_handler_s(chandler);
	r = strerror_s(NULL, 8, EINVAL);
	if (r != EINVAL) return 1;
	if (hcount != 1) return 2;
	return 0;
}
