// FEATURES: libc.stdlib.getenv_s
// ORACLE: none
/* K.3.6.2.1: getenv_s copies the value and reports its untruncated length (including the terminator) in *len */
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
	char v[4096];
	size_t len = 99;
	errno_t rc;

	set_constraint_handler_s(chandler);
	rc = getenv_s(&len, v, sizeof v, "PATH");       /* PATH always exists */
	if (rc != 0) return 1;
	if (len != strlen(getenv("PATH")) + 1) return 2;
	if (strcmp(v, getenv("PATH")) != 0) return 3;
	return 0;
}
