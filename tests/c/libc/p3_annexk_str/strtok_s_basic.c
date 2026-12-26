// FEATURES: libc.string.strtok_s
// ORACLE: none
/* K.3.7.1.7.1: strtok_s splits s1 into tokens; *s1max tracks the elements remaining from *ptr */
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
	char buf[32] = "a,b,,c";
	rsize_t m = (rsize_t)sizeof buf;
	char *p = NULL;
	char *t;

	set_constraint_handler_s(chandler);
	t = strtok_s(buf, &m, ",", &p);
	if (t != buf || t[0] != 'a') return 1;
	if (m != 30) return 2;                         /* 32 - 2: elements left from *ptr */
	t = strtok_s(NULL, &m, ",", &p);               /* continuation uses the context */
	if (t != buf + 2 || t[0] != 'b') return 3;
	if (m != 28) return 4;
	t = strtok_s(NULL, &m, ",", &p);
	if (t != buf + 5 || t[0] != 'c') return 5;
	if (m != 26) return 6;
	t = strtok_s(NULL, &m, ",", &p);               /* exhausted */
	if (t != NULL) return 7;
	if (m != 26) return 8;                        /* still 26: parked on the final null */
	if (hcount != 0) return 9;                     /* no violation anywhere */
	return 0;
}
