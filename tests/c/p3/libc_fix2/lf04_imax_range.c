// PH3-LIBCFIX2: overflow behaviour of strtoimax/strtoumax must be unchanged
// by the EINVAL fix: clamp to INTMAX_MAX / INTMAX_MIN / UINTMAX_MAX with
// errno = ERANGE.  Boundaries are written as string literals so the test
// does not depend on preprocessor arithmetic.
// Expected values probed against host glibc 2.34.
// FEATURES: libc.inttypes.strtoimax libc.inttypes.strtoumax libc.errno.errno
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>

int main(void)
{
	char *e;
	intmax_t r;
	uintmax_t u;

	e = (char *)"x"; errno = 0;
	r = strtoimax("9223372036854775807", &e, 10);
	printf("A %jd %d\n", r, errno == 0);
	e = (char *)"x"; errno = 0;
	r = strtoimax("9223372036854775808", &e, 10);
	printf("B %jd %d\n", r, errno == ERANGE);
	e = (char *)"x"; errno = 0;
	r = strtoimax("-9223372036854775808", &e, 10);
	printf("C %jd %d\n", r, errno == 0);
	e = (char *)"x"; errno = 0;
	r = strtoimax("-9223372036854775809", &e, 10);
	printf("D %jd %d\n", r, errno == ERANGE);
	e = (char *)"x"; errno = 0;
	u = strtoumax("18446744073709551615", &e, 10);
	printf("E %ju %d\n", u, errno == 0);
	e = (char *)"x"; errno = 0;
	u = strtoumax("18446744073709551616", &e, 10);
	printf("F %ju %d\n", u, errno == ERANGE);
	e = (char *)"x"; errno = 0;
	u = strtoumax("-1", &e, 10);
	printf("G %ju %d\n", u, errno == 0);
	return 0;
}
