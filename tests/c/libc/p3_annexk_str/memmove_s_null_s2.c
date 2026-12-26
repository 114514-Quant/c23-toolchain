// FEATURES: libc.string.memmove_s
// ORACLE: none
/* K.3.7.1.2.1: a null s2 is a violation; the destination is zeroed */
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
	char d[8] = {'z','z','z','z','z','z','z','z'};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = memmove_s(d, 8, NULL, 4);
	if (r != EINVAL) return 1;
	if (hcount != 1) return 2;
	if (d[0] != '\0' || d[7] != '\0') return 3;   /* whole s1max zeroed */
	return 0;
}
