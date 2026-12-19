// FEATURES: libc.stdlib.abort_handler_s
// ORACLE: none
// EXIT: -6
/* K.3.6.1.2: abort_handler_s writes the violation message to stderr and calls abort, so the violating call never returns */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char d[4];

	set_constraint_handler_s(NULL);                /* default handler: abort_handler_s */
	(void)strcpy_s(d, 2, "abcdef");                /* must abort */
	return 0;                                      /* never reached */
}
