// FEATURES: libc.stdlib.qsort_s
// ORACLE: none
/* K.3.6.4.1.1: nmemb or size greater than RSIZE_MAX is a violation; returns ERANGE */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <stdint.h>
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

static int cmp0(const void *a, const void *b, void *ctx)
{
	(void)a; (void)b; (void)ctx;
	return 0;
}

int main(void) {
	int a[2] = {2,1};

	set_constraint_handler_s(chandler);
	if (qsort_s(a, (rsize_t)RSIZE_MAX + 1, sizeof(int), cmp0, NULL) != ERANGE) return 1;
	if (hcount != 1) return 2;
	return 0;
}
