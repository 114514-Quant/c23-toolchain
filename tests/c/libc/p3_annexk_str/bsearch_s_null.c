// FEATURES: libc.stdlib.bsearch_s
// ORACLE: none
/* K.3.6.3.1.1: a null key, base or compar is a runtime-constraint violation; returns NULL */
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

static int cmp0(const void *k, const void *e, void *ctx)
{
	(void)k; (void)e; (void)ctx;
	return 0;
}

int main(void) {
	int a[2] = {1,2};
	int key = 1;

	set_constraint_handler_s(chandler);
	if (bsearch_s(NULL, a, 2, sizeof(int), cmp0, NULL) != NULL) return 1;
	if (hcount != 1) return 2;
	if (bsearch_s(&key, NULL, 2, sizeof(int), cmp0, NULL) != NULL) return 3;
	if (hcount != 2) return 4;
	if (bsearch_s(&key, a, 2, sizeof(int), NULL, NULL) != NULL) return 5;
	if (hcount != 3) return 6;
	return 0;
}
