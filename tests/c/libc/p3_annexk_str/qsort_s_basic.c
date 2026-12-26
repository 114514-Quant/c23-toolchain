// FEATURES: libc.stdlib.qsort_s
// ORACLE: none
/* K.3.6.4.1.1: qsort_s sorts with compar receiving (element, element, context); the context is passed through */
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

static int ctx_ok;
static int ctx_bad;

static int cmp(const void *a, const void *b, void *ctx)
{
	int x = *(const int *)a, y = *(const int *)b;

	if (ctx != (void *)&ctx_ok) ctx_bad = 1;
	return (x > y) - (x < y);
}

int main(void) {
	int a[6] = {5,2,9,1,7,3};

	set_constraint_handler_s(chandler);
	if (qsort_s(a, 6, sizeof(int), cmp, &ctx_ok) != 0) return 1;
	if (a[0] != 1 || a[1] != 2 || a[2] != 3 || a[3] != 5 || a[4] != 7 || a[5] != 9) return 2;
	if (ctx_bad) return 3;                          /* context passed through */
	if (hcount != 0) return 4;
	return 0;
}
