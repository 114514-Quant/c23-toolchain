// FEATURES: libc.string.strncpy_s
// ORACLE: none
/* K.3.7.1.5.1: n == 0 stores only the null character */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char d[4] = {'z','z','z','z'};
	errno_t r;

	r = strncpy_s(d, 4, "abc", 0);                 /* n == 0: store only the null */
	if (r != 0) return 1;
	if (d[0] != '\0') return 2;
	return 0;
}
