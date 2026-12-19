// FEATURES: libc.wchar.wmemmove_s
// ORACLE: none
/* K.3.9.2.4.1: wmemmove_s copies n wide characters, correctly handling overlapping objects in both directions */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <errno.h>

int main(void) {
	wchar_t d[8] = {1,2,3,4,5,6,7,8};
	errno_t r;

	/* overlapping, s2 < s1: copy backwards */
	r = wmemmove_s(d + 2, 6, d, 4);
	if (r != 0) return 1;
	if (d[2] != 1 || d[3] != 2 || d[4] != 3 || d[5] != 4) return 2;
	/* overlapping, s2 > s1: copy forwards */
	d[0] = 9; d[1] = 9; d[2] = 1; d[3] = 2; d[4] = 3; d[5] = 4;
	r = wmemmove_s(d, 8, d + 2, 4);
	if (r != 0) return 3;
	if (d[0] != 1 || d[1] != 2 || d[2] != 3 || d[3] != 4) return 4;
	/* non-overlapping */
	{ wchar_t e[4] = {7,7,7,7}; const wchar_t s[2] = {5,6};
	  r = wmemmove_s(e, 4, s, 2);
	  if (r != 0) return 5;
	  if (e[0] != 5 || e[1] != 6 || e[2] != 7) return 6; }
	return 0;
}
