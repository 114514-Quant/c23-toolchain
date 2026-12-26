// FEATURES: libc.string.strcat_s
// ORACLE: none
/* K.3.7.3.1.1: copying between overlapping objects is a violation */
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
	char b[16] = "abc";
	errno_t r;

	set_constraint_handler_s(chandler);
	r = strcat_s(b, 16, b + 1);                    /* s2 inside s1's object */
	if (r != EINVAL) return 1;
	if (hcount != 1) return 2;
	if (b[0] != '\0') return 3;                   /* s1[0] zeroed */
	return 0;
}
