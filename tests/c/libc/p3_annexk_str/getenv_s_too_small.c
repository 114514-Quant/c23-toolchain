// FEATURES: libc.stdlib.getenv_s
// ORACLE: none
/* K.3.6.2.1.1: a value that does not fit is a violation; returns ERANGE and value[0] is the null character */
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
	char v[2];
	size_t len = 99;
	errno_t rc;

	set_constraint_handler_s(chandler);
	rc = getenv_s(&len, v, sizeof v, "PATH");
	if (rc != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (herr != ERANGE) return 3;
	if (v[0] != '\0') return 4;
	return 0;
}
