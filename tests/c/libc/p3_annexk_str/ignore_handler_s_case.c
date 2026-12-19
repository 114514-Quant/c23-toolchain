// FEATURES: libc.stdlib.ignore_handler_s
// ORACLE: none
/* K.3.6.1.3: ignore_handler_s returns without acting; the violating function still performs its mandated output and returns its error indication */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
	char d[4] = {'z','z','z','z'};
	errno_t r;

	set_constraint_handler_s(ignore_handler_s);
	r = strcpy_s(d, 2, "abcdef");                  /* violation: ignored */
	if (r != ERANGE) return 1;
	if (d[0] != '\0') return 2;                    /* mandated output still done */
	return 0;                                      /* reaching this proves no abort */
}
