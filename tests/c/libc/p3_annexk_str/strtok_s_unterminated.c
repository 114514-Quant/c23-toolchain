// FEATURES: libc.string.strtok_s
// ORACLE: none
/* K.3.7.1.7.1: a string not terminated within *s1max elements is a violation; returns NULL */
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
	char buf[3] = {'x','y','z'};                   /* no terminator */
	rsize_t m = (rsize_t)sizeof buf;
	char *p = NULL;
	char *t;

	set_constraint_handler_s(chandler);
	t = strtok_s(buf, &m, ",", &p);
	if (t != NULL) return 1;
	if (hcount != 1) return 2;
	return 0;
}
