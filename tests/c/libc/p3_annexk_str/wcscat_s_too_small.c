// FEATURES: libc.wchar.wcscat_s
// ORACLE: none
/* K.3.9.2.5.1.1: a result that does not fit is a violation; s1[0] is set to the null wide character */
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
	wchar_t d[8] = {L'a',L'b',L'c',L'd',L'\0',0,0,0};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = wcscat_s(d, 8, L"efghij");                 /* 4 + 6 + 1 > 8 */
	if (r != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (d[0] != L'\0') return 3;
	return 0;
}
