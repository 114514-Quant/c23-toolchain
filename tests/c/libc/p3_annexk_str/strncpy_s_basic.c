// FEATURES: libc.string.strncpy_s
// ORACLE: none
/* K.3.7.1.5.1: strncpy_s copies at most n characters plus the terminator; truncation of s2 by n is allowed */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char d[8];
	errno_t r;

	r = strncpy_s(d, 8, "abcdef", 6);
	if (r != 0) return 1;
	if (d[0] != 'a' || d[5] != 'f' || d[6] != '\0') return 2;
	r = strncpy_s(d, 8, "abcdef", 3);              /* n < len: truncate, fits */
	if (r != 0) return 3;
	if (d[0] != 'a' || d[1] != 'b' || d[2] != 'c' || d[3] != '\0') return 4;
	r = strncpy_s(d, 8, "xy", 100);                /* n > len: copy all */
	if (r != 0) return 5;
	if (d[0] != 'x' || d[1] != 'y' || d[2] != '\0') return 6;
	return 0;
}
