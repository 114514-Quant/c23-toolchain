// FEATURES: libc.string.strcpy_s
// ORACLE: none
/* K.3.7.1.4.1: s1max not greater than strnlen_s(s2, s1max) is a violation; s1[0] is set to the null character */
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
	r = strcpy_s(d, 4, "abcdef");
	if (r != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (hptr != (void *)d) return 3;
	if (d[0] != '\0') return 4;                    /* s1[0] zeroed */
	return 0;
}
