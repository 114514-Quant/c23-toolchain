/* PH3-LIBCFIX: strtoimax family regression - valid bases and sign handling
 * must be unchanged by the strtol invalid-base fix. (inttypes.c has its own
 * parse path; its missing errno=EINVAL on invalid base is reported
 * separately and not tested here.) */
// FEATURES: libc.inttypes.strtoimax libc.inttypes.strtoumax libc.errno.errno
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <inttypes.h>

static const char s[] = "42rest";
static const char neg[] = "-42rest";

int main(void)
{
	char *e;
	intmax_t r;
	uintmax_t u;

	e = (char *)s; errno = 0; r = strtoimax(s, &e, 36);
	printf("A %jd %d %d\n", r, errno == 0, e == s + 6);
	e = (char *)neg; errno = 0; r = strtoimax(neg, &e, 10);
	printf("B %jd %d %d\n", r, errno == 0, e == neg + 3);
	e = (char *)s; errno = 0; u = strtoumax(s, &e, 16);
	printf("C %ju %d %d\n", u, errno == 0, e == s + 2);
	e = (char *)0; errno = 0; r = strtoimax("0x2a", &e, 16);
	printf("D %jd %d %d\n", r, errno == 0, *e == 0);
	return 0;
}
