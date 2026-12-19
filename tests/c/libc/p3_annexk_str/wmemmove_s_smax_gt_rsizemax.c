// FEATURES: libc.wchar.wmemmove_s
// ORACLE: none
/* K.3.9.2.4.1.1: s1max greater than RSIZE_MAX is a violation */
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
	wchar_t d[4] = {L'z',L'z',L'z',L'z'};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = wmemmove_s(d, (rsize_t)RSIZE_MAX + 1, L"abc", 4);
	if (r == 0) return 1;                          /* ERANGE */
	if (hcount != 1) return 2;
	return 0;
}
