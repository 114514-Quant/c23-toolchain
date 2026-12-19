// FEATURES: libc.wchar.wcsncat_s
// ORACLE: none
/* K.3.9.2.6.1.1: wcsncat_s appends exactly n elements even when s2 is not null-terminated */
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
	wchar_t d[8] = L"ab";
	const wchar_t s[3] = {L'x',L'y',L'z'};         /* no terminator */
	errno_t r;

	set_constraint_handler_s(chandler);
	r = wcsncat_s(d, 8, s, 3);
	if (r != 0) return 1;                          /* n elements appended */
	if (hcount != 0) return 2;
	if (d[0] != L'a' || d[1] != L'b') return 3;
	if (d[2] != L'x' || d[3] != L'y' || d[4] != L'z') return 5;
	if (d[5] != L'\0') return 6;
	return 0;
}
