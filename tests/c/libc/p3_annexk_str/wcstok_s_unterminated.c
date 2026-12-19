// FEATURES: libc.wchar.wcstok_s
// ORACLE: none
/* K.3.9.2.7.1.1: a string not terminated within *s1max elements is a violation; returns NULL */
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
	wchar_t buf[4] = {L'x',L'y',L'z',0};           /* no terminator within *s1max */
	rsize_t m = 3;
	wchar_t *p = NULL;
	wchar_t *t;

	set_constraint_handler_s(chandler);
	t = wcstok_s(buf, &m, L"", &p);
	if (t != NULL) return 1;
	if (hcount != 1) return 2;
	return 0;
}
