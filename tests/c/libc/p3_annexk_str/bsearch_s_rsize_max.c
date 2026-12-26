// FEATURES: libc.stdlib.bsearch_s
// ORACLE: none
/* K.3.6.3.1.1: nmemb or size greater than RSIZE_MAX is a runtime-constraint violation; bsearch_s returns a
   null pointer and the handler is called exactly once per violating call (FIX-P2-MAN61) */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
static int hcount;
static errno_t herr;
static void chandler(const char *restrict msg, void *restrict ptr, errno_t error)
{
	(void)msg; (void)ptr;
	hcount++;
	herr = error;
}
static int cmp(const void *k, const void *e, void *ctx)
{
	(void)ctx;
	return *(const int *)k - *(const int *)e;
}
int main(void) {
	int a[3] = {1, 2, 3};
	int key = 2;
	void *r;

	set_constraint_handler_s(chandler);
	r = bsearch_s(&key, a, (rsize_t)RSIZE_MAX + 1, sizeof a[0], cmp, NULL);
	if (r != NULL) return 1;
	if (hcount != 1 || herr == 0) return 2;
	r = bsearch_s(&key, a, 3, (rsize_t)RSIZE_MAX + 1, cmp, NULL);
	if (r != NULL) return 3;
	if (hcount != 2) return 4;
	r = bsearch_s(&key, a, 3, sizeof a[0], cmp, NULL);   /* valid call: found, no violation */
	if (r != &a[1]) return 5;
	if (hcount != 2) return 6;
	return 0;
}
