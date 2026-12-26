// FEATURES: libc.stdlib.bsearch_s
// ORACLE: none
/* K.3.6.3.1.1: bsearch_s finds the element with compar receiving (key, element, context); a null context is allowed */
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

static int cmp(const void *k, const void *e, void *ctx)
{
	int a = *(const int *)k, b = *(const int *)e;

	if (ctx != (void *)&ctx_ok) ctx_bad = 1;
	return (a > b) - (a < b);
}

int main(void) {
	int a[7] = {1,3,5,7,9,11,13};
	int key;
	void *p;

	set_constraint_handler_s(chandler);
	key = 7;
	p = bsearch_s(&key, a, 7, sizeof(int), cmp, &ctx_ok);
	if (p == NULL || *(int *)p != 7) return 1;
	if (p != (void *)(a + 3)) return 2;
	key = 4;
	if (bsearch_s(&key, a, 7, sizeof(int), cmp, &ctx_ok) != NULL) return 3;
	if (ctx_bad) return 5;                          /* context passed through */
	key = 1;
	p = bsearch_s(&key, a, 7, sizeof(int), cmp, NULL);   /* NULL context is allowed */
	if (p == NULL || *(int *)p != 1) return 4;
	if (hcount != 0) return 6;
	return 0;
}
