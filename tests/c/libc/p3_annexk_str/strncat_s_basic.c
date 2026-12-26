// FEATURES: libc.string.strncat_s
// ORACLE: none
/* K.3.7.3.2.1: strncat_s appends at most n characters of s2 plus the terminator */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char d[16];
	errno_t r;

	d[0] = '\0';
	r = strncat_s(d, 16, "abcdef", 3);            /* n < len: copy n */
	if (r != 0) return 1;
	if (d[0] != 'a' || d[1] != 'b' || d[2] != 'c' || d[3] != '\0') return 2;
	r = strncat_s(d, 16, "xyz", 100);             /* n > len: copy all of s2 */
	if (r != 0) return 3;
	if (d[3] != 'x' || d[5] != 'z' || d[6] != '\0') return 4;
	return 0;
}
