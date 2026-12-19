// FEATURES: libc.wchar.wcstok_s
// ORACLE: none
/* K.3.9.2.7.1: wcstok_s splits s1 into tokens; *s1max tracks the elements remaining from *ptr */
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
	wchar_t buf[32] = L"a,b,,c";
	rsize_t m = (rsize_t)(sizeof buf / sizeof(wchar_t));
	wchar_t *p = NULL;
	wchar_t *t;

	set_constraint_handler_s(chandler);
	t = wcstok_s(buf, &m, L",", &p);
	if (t != buf || t[0] != L'a') return 1;
	if (m != 30) return 2;                         /* 32 - 2: elements left from *ptr */
	t = wcstok_s(NULL, &m, L",", &p);
	if (t != buf + 2 || t[0] != L'b') return 3;
	if (m != 28) return 4;
	t = wcstok_s(NULL, &m, L",", &p);
	if (t != buf + 5 || t[0] != L'c') return 5;
	if (m != 26) return 6;
	t = wcstok_s(NULL, &m, L",", &p);
	if (t != NULL) return 7;
	if (m != 26) return 8;
	if (hcount != 0) return 9;
	return 0;
}
