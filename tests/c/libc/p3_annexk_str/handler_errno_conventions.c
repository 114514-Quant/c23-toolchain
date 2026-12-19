// FEATURES: libc.stdlib.set_constraint_handler_s
// ORACLE: none
/* K.3.6.1.1: the handler receives the errno_t error of the violation (EINVAL for null pointers, ERANGE for size errors) */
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
	constraint_handler_t prev;
	errno_t r;

	prev = set_constraint_handler_s(chandler);
	if (prev == NULL) return 1;                    /* the default is abort_handler_s */
	if (prev != abort_handler_s) return 2;
	if (set_constraint_handler_s(chandler) != chandler) return 3;
	if (set_constraint_handler_s(NULL) != chandler) return 4;  /* NULL restores default */
	if (set_constraint_handler_s(chandler) != abort_handler_s) return 5;

	r = strcpy_s(d, 8, "ok");
	if (r != 0 || hcount != 0) return 6;           /* no violation: no handler call */
	r = strcpy_s(NULL, 8, "x");
	if (r != EINVAL || hcount != 1 || herr != EINVAL) return 7;
	r = strcpy_s(d, 2, "toolong");
	if (r != ERANGE || hcount != 2 || herr != ERANGE) return 8;
	return 0;
}
