// FEATURES: libc.string.memcpy_s
// ORACLE: none
/* K.3.7.1.1.1: memcpy_s copies exactly n bytes; n == 0 copies nothing, also from a null s2 */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char d[16];
	errno_t r;
	int i;

	for (i = 0; i < 16; i++) d[i] = (char)0x7f;
	r = memcpy_s(d, 16, "abc", 4);
	if (r != 0) return 1;
	if (d[0] != 'a' || d[1] != 'b' || d[2] != 'c' || d[3] != '\0') return 2;
	if (d[4] != (char)0x7f) return 3;               /* only n bytes copied */
	r = memcpy_s(d, 16, "xy", 0);                   /* n == 0: nothing copied */
	if (r != 0) return 4;
	if (d[0] != 'a') return 5;
	r = memcpy_s(d, 16, NULL, 0);                   /* n == 0 with a null s2 */
	if (r != 0) return 6;
	return 0;
}
