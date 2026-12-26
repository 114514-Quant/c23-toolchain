// FEATURES: libc.wchar.wcsncpy_s
// ORACLE: none
/* K.3.9.2.2.1: wcsncpy_s copies at most n wide characters plus the terminator; truncation of s2 by n is allowed */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <errno.h>

int main(void) {
	wchar_t d[8];
	errno_t r;

	r = wcsncpy_s(d, 8, L"abcdef", 6);
	if (r != 0) return 1;
	if (d[0] != L'a' || d[5] != L'f' || d[6] != L'\0') return 2;
	r = wcsncpy_s(d, 8, L"abcdef", 3);            /* n < len: truncate */
	if (r != 0) return 3;
	if (d[0] != L'a' || d[2] != L'c' || d[3] != L'\0') return 4;
	return 0;
}
