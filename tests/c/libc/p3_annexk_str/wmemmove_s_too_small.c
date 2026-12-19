// FEATURES: libc.wchar.wmemmove_s
// ORACLE: none
/* K.3.9.2.4.1: n greater than s1max is a violation; s1[0] is set to the null wide character */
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
	const wchar_t s[6] = {1,2,3,4,5,6};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = wmemmove_s(d, 4, s, 6);                    /* n > s1max */
	if (r != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (d[0] != L'\0') return 3;
	return 0;
}
