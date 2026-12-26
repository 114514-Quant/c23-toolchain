// FEATURES: libc.string.strerror_s
// ORACLE: none
/* K.3.7.4.4.1: a message that does not fit is truncated to "..." and returns ERANGE (not a violation) */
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
	char d[8];
	errno_t r;
	size_t len = strerrorlen_s(EINVAL);

	if (len < 8) return 9;                         /* the message must be longer */
	r = strerror_s(d, sizeof d, EINVAL);
	if (r != ERANGE) return 1;
	if (hcount != 0) return 2;                     /* truncation is not a violation */
	if (strlen(d) != 7) return 3;                  /* smax - 1 characters */
	if (d[4] != '.' || d[5] != '.' || d[6] != '.') return 3;
	return 0;
}
