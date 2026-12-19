// FEATURES: libc.string.memmove_s
// ORACLE: none
/* K.3.7.1.2.1: s1max greater than RSIZE_MAX is a violation; nothing is written */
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
	char d[4] = {'z','z','z','z'};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = memmove_s(d, (rsize_t)RSIZE_MAX + 1, "abc", 4);
	if (r != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (d[0] != 'z') return 3;                     /* s1max invalid: no zeroing */
	return 0;
}
