// FEATURES: libc.stdlib.qsort_s
// ORACLE: none
/* K.3.6.4.1.1: a null compar (or base with nmemb != 0) is a violation; returns EINVAL */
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
	int a[2] = {2,1};

	set_constraint_handler_s(chandler);
	if (qsort_s(a, 2, sizeof(int), NULL, NULL) != EINVAL) return 1;
	if (hcount != 1) return 2;
	return 0;
}
