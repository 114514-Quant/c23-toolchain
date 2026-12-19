// FEATURES: libc.string.strerror_s
// ORACLE: none
/* K.3.7.4.4.1: strerror_s copies the message of errnum; strerrorlen_s gives its untruncated length */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char d[64];
	errno_t r;
	const char *m = strerror(EINVAL);

	r = strerror_s(d, sizeof d, EINVAL);
	if (r != 0) return 1;
	if (d[0] == '\0') return 2;
	if (strlen(d) != strlen(m)) return 3;          /* same message as strerror */
	if (strerrorlen_s(EINVAL) != strlen(m)) return 4;
	return 0;
}
