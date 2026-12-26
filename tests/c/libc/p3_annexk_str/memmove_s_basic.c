// FEATURES: libc.string.memmove_s
// ORACLE: none
/* K.3.7.1.2.1: memmove_s copies n bytes, correctly handling overlapping objects in both directions */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char b[16] = "abcdefg";
	errno_t r;

	/* overlapping, s2 < s1: must copy as memmove does (backwards) */
	r = memmove_s(b + 2, 14, b, 8);
	if (r != 0) return 1;
	if (b[0] != 'a' || b[1] != 'b') return 2;
	if (b[2] != 'a' || b[3] != 'b' || b[4] != 'c' || b[5] != 'd') return 3;
	if (b[6] != 'e' || b[7] != 'f' || b[8] != 'g' || b[9] != '\0') return 4;
	/* overlapping, s2 > s1: forwards */
	r = memmove_s(b, 16, b + 2, 8);
	if (r != 0) return 5;
	if (b[0] != 'a' || b[1] != 'b' || b[2] != 'c' || b[3] != 'd') return 6;
	if (b[4] != 'e' || b[5] != 'f' || b[6] != 'g' || b[7] != '\0') return 7;
	return 0;
}
