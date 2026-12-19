// FEATURES: libc.wchar.wcsncpy_s
// ORACLE: none
/* K.3.9.2.2.1.1: s1max == 0 with s2 not null is a violation */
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
	wchar_t d[4] = L"ab";
	errno_t r;

	set_constraint_handler_s(chandler);
	r = wcsncpy_s(d, 0, L"abc", 1);                /* s1max == 0 with s2 */
	if (r == 0) return 1;                          /* ERANGE */
	if (hcount != 1) return 2;
	return 0;
}
