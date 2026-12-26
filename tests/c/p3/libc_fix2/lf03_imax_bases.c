// PH3-LIBCFIX2: valid-base behaviour of strtoimax/strtoumax must be
// unchanged by the EINVAL fix.  Boundary bases 0, 2 and 36, the 0x prefix
// (including "0x" with no hex digit), leading whitespace and signs.
// Expected values probed against host glibc 2.34 (strtoimax/strtoumax).
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>

int main(void)
{
	char *e;
	intmax_t r;
	uintmax_t u;

	e = (char *)"42rest"; errno = 0;
	r = strtoimax("42rest", &e, 0);
	printf("A %jd %d %d\n", r, errno == 0, e == (char *)"42rest" + 2);
	e = (char *)"42rest"; errno = 0;
	r = strtoimax("42rest", &e, 36);
	printf("B %jd %d %d\n", r, errno == 0, e == (char *)"42rest" + 6);
	e = (char *)"0x2a"; errno = 0;
	r = strtoimax("0x2a", &e, 0);
	printf("C %jd %d %d\n", r, errno == 0, e == (char *)"0x2a" + 4);
	e = (char *)"0x"; errno = 0;
	r = strtoimax("0x", &e, 0);
	printf("D %jd %d %d\n", r, errno == 0, e == (char *)"0x" + 1);
	e = (char *)"0x"; errno = 0;
	r = strtoimax("0x", &e, 16);
	printf("E %jd %d %d\n", r, errno == 0, e == (char *)"0x" + 1);
	e = (char *)"  -42junk"; errno = 0;
	r = strtoimax("  -42junk", &e, 10);
	printf("F %jd %d %d\n", r, errno == 0, e == (char *)"  -42junk" + 5);
	e = (char *)"-0"; errno = 0;
	r = strtoimax("-0", &e, 10);
	printf("G %jd %d %d\n", r, errno == 0, e == (char *)"-0" + 2);
	e = (char *)"1011"; errno = 0;
	r = strtoimax("1011", &e, 2);
	printf("H %jd %d %d\n", r, errno == 0, e == (char *)"1011" + 4);
	e = (char *)"zz"; errno = 0;
	u = strtoumax("zz", &e, 36);
	printf("I %ju %d %d\n", u, errno == 0, e == (char *)"zz" + 2);
	e = (char *)"-1"; errno = 0;
	u = strtoumax("-1", &e, 10);
	printf("J %ju %d %d\n", u, errno == 0, e == (char *)"-1" + 2);
	e = (char *)"+7"; errno = 0;
	u = strtoumax("+7", &e, 8);
	printf("K %ju %d %d\n", u, errno == 0, e == (char *)"+7" + 2);
	return 0;
}
