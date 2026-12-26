// FEATURES: libc.stdlib.getenv_s
// ORACLE: none
/* K.3.6.2.1.1: a null len is a runtime-constraint violation; returns EINVAL */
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
	char v[8];
	errno_t rc;

	set_constraint_handler_s(chandler);
	rc = getenv_s(NULL, v, sizeof v, "PATH");
	if (rc != EINVAL) return 1;
	if (hcount != 1) return 2;
	return 0;
}
