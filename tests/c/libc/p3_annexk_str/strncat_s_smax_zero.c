// FEATURES: libc.string.strncat_s
// ORACLE: none
/* K.3.7.3.2.1: s1max == 0 with s2 not null is a violation */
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
	char d[4] = "ab";
	errno_t r;

	set_constraint_handler_s(chandler);
	r = strncat_s(d, 0, "cd", 1);                  /* s1max == 0 with s2 */
	if (r != ERANGE) return 1;                     /* len1 >= s1max: ERANGE */
	if (hcount != 1) return 2;
	return 0;
}
