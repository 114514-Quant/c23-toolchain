// FEATURES: libc.string.strncpy_s
// ORACLE: none
/* K.3.7.1.5.1: a null s1 or s2 is a runtime-constraint violation; returns EINVAL */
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
	r = strncpy_s(NULL, 4, "abc", 2);
	if (r != EINVAL) return 1;
	if (hcount != 1) return 2;
	return 0;
}
