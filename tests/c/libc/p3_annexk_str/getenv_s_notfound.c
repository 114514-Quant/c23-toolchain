// FEATURES: libc.stdlib.getenv_s
// ORACLE: none
/* K.3.6.2.1: a name that is not in the environment sets *len to 0 and value[0] to the null character and returns 0 */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>
static int hcount;
static errno_t herr;
static void *hptr;

static void chandler(const char *restrict msg, void *restrict ptr, errno_t error)
{
	(void)msg;
	hcount++;
	hptr = ptr;
	herr = error;
}

int main(void) {
	char v[8] = {'z','z','z','z','z','z','z','z'};
	size_t len = 99;
	errno_t rc;

	set_constraint_handler_s(chandler);
	rc = getenv_s(&len, v, sizeof v, "C23_ANNEXK_NO_SUCH_VAR_XYZ");
	if (rc != 0) return 1;                          /* not found: not a violation */
	if (hcount != 0) return 2;
	if (len != 0) return 3;
	if (v[0] != '\0') return 4;
	return 0;
}
