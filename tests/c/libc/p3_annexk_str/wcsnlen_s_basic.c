// FEATURES: libc.wchar.wcsnlen_s
// ORACLE: none
/* K.3.9.2.8.1: wcsnlen_s returns the length bounded by smax; a null s returns 0 */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <errno.h>

int main(void) {
	wchar_t u[4] = {L'x',L'y',L'z',L'w'};          /* no terminator */

	if (wcsnlen_s(L"abc", 16) != 3) return 1;
	if (wcsnlen_s(L"abc", 2) != 2) return 2;       /* cutoff */
	if (wcsnlen_s(u, 4) != 4) return 3;
	if (wcsnlen_s(NULL, 8) != 0) return 4;
	return 0;
}
