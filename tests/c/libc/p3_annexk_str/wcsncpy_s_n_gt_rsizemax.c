// FEATURES: libc.wchar.wcsncpy_s
// ORACLE: none
/* K.3.9.2.2.1.1: n greater than RSIZE_MAX is a violation; returns ERANGE */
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
#include <stdint.h>

int main(void) {
	wchar_t d[8] = {L'z',L'z',L'z',L'z',L'z',L'z',L'z',L'z'};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = wcsncpy_s(d, 8, L"abc", (rsize_t)RSIZE_MAX + 1);
	if (r != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (d[0] != L'\0') return 3;                  /* zeroed */
	return 0;
}
