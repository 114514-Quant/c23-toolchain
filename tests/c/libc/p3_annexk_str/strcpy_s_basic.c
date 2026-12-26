// FEATURES: libc.string.strcpy_s
// ORACLE: none
/* K.3.7.1.4.1: strcpy_s copies the string including the terminator; only the copied bytes are touched */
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

	set_constraint_handler_s(chandler);
	r = strcpy_s(d, 8, "abc");
	if (r != 0) return 1;
	if (d[0] != 'a' || d[1] != 'b' || d[2] != 'c' || d[3] != '\0') return 2;
	r = strcpy_s(d, 8, "");
	if (r != 0) return 3;
	if (d[0] != '\0') return 4;
	r = strcpy_s(d, 1, "x");                       /* only the terminator fits */
	if (r == 0) return 5;
	if (d[0] != '\0') return 6;
	return 0;
}
