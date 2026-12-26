// FEATURES: libc.stdlib.qsort_s
// ORACLE: none
/* K.3.6.4.1.1: a null base with nmemb != 0 is a violation; returns EINVAL */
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

static int cmp0(const void *a, const void *b, void *ctx)
{
	(void)a; (void)b; (void)ctx;
	return 0;
}

int main(void) {
	set_constraint_handler_s(chandler);
	if (qsort_s(NULL, 2, sizeof(int), cmp0, NULL) != EINVAL) return 1;
	if (hcount != 1) return 2;
	if (qsort_s(NULL, 0, sizeof(int), cmp0, NULL) != 0) return 3;  /* nothing to sort */
	if (hcount != 1) return 4;
	return 0;
}
