// FEATURES: libc.string.strnlen_s
// ORACLE: none
/* K.3.7.4.6.1: strnlen_s returns the length bounded by smax; a null s returns 0 */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	if (strnlen_s("abc", 16) != 3) return 1;
	if (strnlen_s("abc", 3) != 3) return 2;        /* terminator within smax */
	if (strnlen_s("abcdef", 4) != 4) return 3;     /* cutoff: no terminator */
	if (strnlen_s("", 8) != 0) return 4;
	if (strnlen_s(NULL, 8) != 0) return 5;         /* null: 0, no violation */
	return 0;
}
