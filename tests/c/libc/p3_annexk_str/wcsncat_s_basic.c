// FEATURES: libc.wchar.wcsncat_s
// ORACLE: none
/* K.3.9.2.6.1.1: wcsncat_s appends at most n wide characters of s2 plus the terminator */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <errno.h>

int main(void) {
	wchar_t d[16] = {L'a',L'b',L'\0'};
	wchar_t e[16] = {L'\0'};
	errno_t r;

	r = wcsncat_s(d, 16, L"abcdef", 3);           /* n < len: append n chars */
	if (r != 0) return 1;
	if (d[0] != L'a' || d[1] != L'b' || d[2] != L'a' || d[3] != L'b' ||
	    d[4] != L'c' || d[5] != L'\0') return 2;   /* "ab" + "abc" = "ababc" */
	r = wcsncat_s(d, 16, L"xyz", 100);            /* n > len: append all of s2 */
	if (r != 0) return 3;
	if (d[5] != L'x' || d[6] != L'y' || d[7] != L'z' || d[8] != L'\0') return 4;
	r = wcsncat_s(e, 16, L"q", 0);                /* n == 0: append nothing */
	if (r != 0) return 5;
	if (e[0] != L'\0') return 6;
	return 0;
}
