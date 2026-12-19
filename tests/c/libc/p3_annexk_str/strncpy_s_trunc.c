// FEATURES: libc.string.strncpy_s
// ORACLE: none
/* K.3.7.1.5.1: n >= s1max and strnlen_s(s2, n) >= s1max is a violation (no truncation); s1[0] is set to the null character */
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
	r = strncpy_s(d, 4, "abcdef", 6);              /* len >= s1max: no truncation */
	if (r != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (d[0] != '\0') return 3;
	return 0;
}
