// FEATURES: libc.wchar.wmemcpy_s
// ORACLE: none
/* K.3.9.2.3.1: wmemcpy_s copies exactly n wide characters; n == 0 copies nothing, also from a null s2 */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <errno.h>

int main(void) {
	wchar_t d[8] = {1,1,1,1,1,1,1,1};
	const wchar_t s[4] = {10,20,30,40};
	errno_t r;

	r = wmemcpy_s(d, 8, s, 4);
	if (r != 0) return 1;
	if (d[0] != 10 || d[3] != 40 || d[4] != 1) return 2;
	r = wmemcpy_s(d, 8, s, 0);                     /* n == 0 */
	if (r != 0) return 3;
	return 0;
}
