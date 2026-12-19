// FEATURES: libc.wchar.wcsncpy_s
// ORACLE: none
/* K.3.9.2.2.1.1: n >= s1max and wcsnlen_s(s2, n) >= s1max is a violation (no truncation) */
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
	wchar_t d[4] = {L'z','z','z','z'};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = wcsncpy_s(d, 4, L"abcdef", 6);             /* len >= s1max */
	if (r != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (d[0] != L'\0') return 3;
	return 0;
}
