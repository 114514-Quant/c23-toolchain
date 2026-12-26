// FEATURES: libc.string.memset_s
// ORACLE: none
/* K.3.7.4.1.1: memset_s stores c into the first n bytes; nothing beyond n is touched */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char d[8];
	errno_t r;
	int i;

	for (i = 0; i < 8; i++) d[i] = 'z';
	r = memset_s(d, 8, 0x41, 4);
	if (r != 0) return 1;
	for (i = 0; i < 4; i++) if (d[i] != 'A') return 2;
	if (d[4] != 'z') return 3;                     /* only n bytes */
	r = memset_s(d, 8, 0, 0);                      /* n == 0 */
	if (r != 0) return 4;
	if (d[0] != 'A') return 5;
	return 0;
}
