// FEATURES: libc.wchar.wcstok_s
// ORACLE: none
/* K.3.9.2.7.1.1: a null s1max, ptr or sep is a violation; returns NULL */
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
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
	wchar_t buf[8] = L"abc";
	rsize_t m = (rsize_t)(sizeof buf / sizeof(wchar_t));
	wchar_t *p = NULL;
	wchar_t *t;

	set_constraint_handler_s(chandler);
	t = wcstok_s(NULL, &m, L",", &p);              /* first call with s1 == NULL */
	if (t != NULL) return 1;
	if (hcount != 1) return 2;
	t = wcstok_s(buf, &m, L",", NULL);             /* null ptr */
	if (t != NULL) return 3;
	if (hcount != 2) return 4;
	return 0;
}
