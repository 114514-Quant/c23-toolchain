// FEATURES: libc.wchar.wcscat_s
// ORACLE: none
/* K.3.9.2.5.1.1: copying between overlapping objects is a violation */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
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
	wchar_t b[16] = L"abc";
	errno_t r;

	set_constraint_handler_s(chandler);
	r = wcscat_s(b, 16, b + 1);                    /* s2 inside s1's object */
	if (r != EINVAL) return 1;
	if (hcount != 1) return 2;
	return 0;
}
