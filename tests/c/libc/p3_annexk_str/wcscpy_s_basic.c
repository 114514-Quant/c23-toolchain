// FEATURES: libc.wchar.wcscpy_s
// ORACLE: none
/* K.3.9.2.1.1: wcscpy_s copies the wide string including the terminator */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <errno.h>

int main(void) {
	wchar_t d[8];
	errno_t r;

	r = wcscpy_s(d, 8, L"abc");
	if (r != 0) return 1;
	if (d[0] != L'a' || d[1] != L'b' || d[2] != L'c' || d[3] != L'\0') return 2;
	r = wcscpy_s(d, 8, L"");
	if (r != 0) return 3;
	if (d[0] != L'\0') return 4;
	return 0;
}
