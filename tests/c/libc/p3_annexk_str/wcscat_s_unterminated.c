// FEATURES: libc.wchar.wcscat_s
// ORACLE: none
/* K.3.9.2.5.1.1: s1 without a terminator within s1max elements is a violation */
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
	wchar_t d[3] = {L'x',L'y',L'z'};               /* no terminator */
	errno_t r;

	set_constraint_handler_s(chandler);
	r = wcscat_s(d, 3, L"a");
	if (r == 0) return 1;                          /* ERANGE */
	if (hcount != 1) return 2;
	return 0;
}
