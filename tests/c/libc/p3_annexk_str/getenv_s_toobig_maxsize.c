// FEATURES: libc.stdlib.getenv_s
// ORACLE: none
/* K.3.6.2.1.1: maxsize greater than RSIZE_MAX is a runtime-constraint violation; returns ERANGE */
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
	size_t len = 99;
	char buf[8] = {'z','z','z','z','z','z','z','z'};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = getenv_s(&len, buf, (rsize_t)RSIZE_MAX + 1, "PATH");
	if (r != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (buf[0] != '\0') return 3;                 /* value[0] zeroed */
	return 0;
}
