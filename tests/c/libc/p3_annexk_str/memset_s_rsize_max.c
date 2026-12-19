// FEATURES: libc.string.memset_s
// ORACLE: none
/* K.3.7.4.1.1: n greater than RSIZE_MAX is a violation; smax bytes are still stored */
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
	errno_t rc;

	set_constraint_handler_s(chandler);
	rc = memset_s(d, 4, 0x00, (rsize_t)RSIZE_MAX + 1);
	if (rc != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (d[0] != '\0' || d[3] != '\0') return 3;   /* smax bytes still stored */
	return 0;
}
