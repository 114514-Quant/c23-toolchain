// FEATURES: libc.string.strerror_s
// ORACLE: none
/* K.3.7.4.4.1: a null s or zero smax is a violation; returns EINVAL and writes nothing */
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
	r = strerror_s(d, 0, EINVAL);                  /* smax == 0 */
	if (r != EINVAL) return 1;
	if (hcount != 1) return 2;
	if (d[0] != 'z') return 3;                     /* nothing written */
	return 0;
}
