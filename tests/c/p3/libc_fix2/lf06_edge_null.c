// PH3-LIBCFIX2: edge inputs and a NULL endptr.  With endptr == NULL the
// functions must not crash and must still return the right value / errno.
// No-conversion inputs ("", "+", "-", "   ") return 0 with errno untouched
// (glibc leaves errno alone when no digits were consumed).
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>

int main(void)
{
	intmax_t r;
	uintmax_t u;

	errno = 0;
	r = strtoimax("", (char **)0, 10);
	printf("A %jd %d\n", r, errno == 0);
	errno = 0;
	r = strtoimax("+", (char **)0, 10);
	printf("B %jd %d\n", r, errno == 0);
	errno = 0;
	r = strtoimax("-", (char **)0, 10);
	printf("C %jd %d\n", r, errno == 0);
	errno = 0;
	r = strtoimax("   ", (char **)0, 10);
	printf("D %jd %d\n", r, errno == 0);
	errno = 0;
	r = strtoimax("0x", (char **)0, 16);
	printf("E %jd %d\n", r, errno == 0);
	errno = 0;
	u = strtoumax("42", (char **)0, 16);
	printf("F %ju %d\n", u, errno == 0);
	errno = 42;
	r = strtoimax("42rest", (char **)0, 37);
	printf("G %jd %d\n", r, errno == EINVAL);
	return 0;
}
