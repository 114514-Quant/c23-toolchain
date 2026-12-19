// FEATURES: libc.string.strcat_s
// ORACLE: none
/* K.3.7.3.1.1: s1 without a terminator within s1max elements is a violation */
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
	char d[8];
	errno_t r;
	int i;

	for (i = 0; i < 8; i++) d[i] = 'x';            /* no terminator within s1max */
	set_constraint_handler_s(chandler);
	r = strcat_s(d, 8, "y");
	if (r != ERANGE) return 1;
	if (hcount != 1) return 2;
	if (d[0] != '\0') return 3;
	return 0;
}
