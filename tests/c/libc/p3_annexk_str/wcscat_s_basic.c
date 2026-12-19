// FEATURES: libc.wchar.wcscat_s
// ORACLE: none
/* K.3.9.2.5.1.1: wcscat_s appends s2 to the null-terminated wide string in s1 */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <errno.h>

int main(void) {
	wchar_t d[16] = {L'\0'};
	errno_t r;

	r = wcscat_s(d, 16, L"abc");
	if (r != 0) return 1;
	if (d[0] != L'a' || d[3] != L'\0') return 2;
	r = wcscat_s(d, 16, L"def");
	if (r != 0) return 3;
	if (d[0] != L'a' || d[5] != L'f' || d[6] != L'\0') return 4;
	return 0;
}
