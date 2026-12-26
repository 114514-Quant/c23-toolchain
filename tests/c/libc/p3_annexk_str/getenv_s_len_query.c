// FEATURES: libc.stdlib.getenv_s
// ORACLE: none
/* K.3.6.2.1: a null value is a length query; *len is still set */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	size_t len = 0;
	errno_t rc;

	rc = getenv_s(&len, NULL, 0, "PATH");           /* value == NULL: length only */
	if (rc != 0) return 1;
	if (len != strlen(getenv("PATH")) + 1) return 2;
	return 0;
}
