// FEATURES: libc.string.strncat_s
// ORACLE: none
/* K.3.7.3.2.1: n == 0 appends only the terminator */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char d[8] = "abc";
	errno_t r;

	r = strncat_s(d, 8, "xyz", 0);                /* n == 0: only the terminator */
	if (r != 0) return 1;
	if (d[0] != 'a' || d[1] != 'b' || d[2] != 'c' || d[3] != '\0') return 2;
	return 0;
}
