// FEATURES: libc.string.strcpy_s
// ORACLE: none
/* K.3.7.1.4.1: s1max == 0 with s2 not null is a runtime-constraint violation */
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
	char d[4] = {'z','z','z','z'};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = strcpy_s(d, 0, "abc");
	if (r == 0) return 1;                          /* s1max == 0 is a violation */
	if (hcount != 1) return 2;
	if (d[0] != 'z') return 3;                     /* nothing writable: no zeroing */
	return 0;
}
