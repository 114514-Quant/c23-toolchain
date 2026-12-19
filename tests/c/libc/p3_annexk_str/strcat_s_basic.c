// FEATURES: libc.string.strcat_s
// ORACLE: none
/* K.3.7.3.1.1: strcat_s appends s2 to the null-terminated string in s1 */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char d[16];
	errno_t r;

	d[0] = '\0';
	r = strcat_s(d, 16, "abc");
	if (r != 0) return 1;
	if (d[0] != 'a' || d[3] != '\0') return 2;
	r = strcat_s(d, 16, "def");
	if (r != 0) return 3;
	if (d[0] != 'a' || d[5] != 'f' || d[6] != '\0') return 4;
	return 0;
}
