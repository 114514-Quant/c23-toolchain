// FEATURES: libc.string.strtok_s
// ORACLE: none
/* K.3.7.1.7.1: a null s1max, ptr or sep is a violation; returns NULL */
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
	char buf[8] = "abc";
	rsize_t m = (rsize_t)sizeof buf;
	char *p = NULL;
	char *t;

	set_constraint_handler_s(chandler);
	t = strtok_s(NULL, &m, ",", &p);               /* first call with s1 == NULL */
	if (t != NULL) return 1;
	if (hcount != 1) return 2;
	t = strtok_s(buf, &m, ",", NULL);              /* null ptr */
	if (t != NULL) return 3;
	if (hcount != 2) return 4;
	t = strtok_s(buf, NULL, ",", &p);              /* null s1max */
	if (t != NULL) return 5;
	if (hcount != 3) return 6;
	return 0;
}
