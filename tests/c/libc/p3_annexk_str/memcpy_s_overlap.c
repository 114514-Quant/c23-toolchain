// FEATURES: libc.string.memcpy_s
// ORACLE: none
/* K.3.7.1.1.1: copying between overlapping objects is a violation; use memmove_s */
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
	char d[8] = {'a','b','c','d','e','f','g','h'};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = memcpy_s(d, 8, d + 1, 3);                  /* s1 < s2: overlap */
	if (r != EINVAL) return 1;
	if (hcount != 1) return 2;
	if (hptr != (void *)d) return 3;
	if (d[0] != '\0') return 4;                    /* s1[0] zeroed */
	return 0;
}
