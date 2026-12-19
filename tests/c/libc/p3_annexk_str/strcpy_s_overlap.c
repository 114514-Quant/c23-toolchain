// FEATURES: libc.string.strcpy_s
// ORACLE: none
/* K.3.7.1.4.1: copying between overlapping objects is a violation */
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
	char b[16] = "abcdef";
	errno_t r;

	set_constraint_handler_s(chandler);
	r = strcpy_s(b + 1, 15, b);                    /* s1 inside s2's extent */
	if (r != EINVAL) return 1;
	if (hcount != 1) return 2;
	if (b[0] != 'a' || b[1] != '\0') return 3;    /* s1[0] zeroed */
	return 0;
}
