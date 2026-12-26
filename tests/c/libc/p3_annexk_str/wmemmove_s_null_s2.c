// FEATURES: libc.wchar.wmemmove_s
// ORACLE: none
/* K.3.9.2.4.1.1: a null s2 is a violation; s1[0] is set to the null wide character */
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
	wchar_t d[8] = {L'z',L'z',L'z',L'z',L'z',L'z',L'z',L'z'};
	errno_t r;

	set_constraint_handler_s(chandler);
	r = wmemmove_s(d, 8, NULL, 4);
	if (r == 0) return 1;                          /* EINVAL */
	if (hcount != 1) return 2;
	if (d[0] != L'\0') return 3;                  /* zeroed */
	return 0;
}
