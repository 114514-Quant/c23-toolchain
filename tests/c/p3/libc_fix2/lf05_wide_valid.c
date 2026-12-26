// PH3-LIBCFIX2: valid-base behaviour of wcstoimax/wcstoumax must match the
// narrow functions (same parse path shape, wide digits).  Expected values
// probed against host glibc 2.34 (wcstoimax/wcstoumax).
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>

int main(void)
{
	wchar_t *e;
	intmax_t r;
	uintmax_t u;

	e = (wchar_t *)L"x"; errno = 0;
	r = wcstoimax(L"42rest", &e, 0);
	printf("A %jd %d\n", r, errno == 0);
	e = (wchar_t *)L"x"; errno = 0;
	r = wcstoimax(L"0x2a", &e, 16);
	printf("B %jd %d\n", r, errno == 0);
	e = (wchar_t *)L"x"; errno = 0;
	r = wcstoimax(L"  -42junk", &e, 10);
	printf("C %jd %d\n", r, errno == 0);
	e = (wchar_t *)L"x"; errno = 0;
	r = wcstoimax(L"-0", &e, 10);
	printf("D %jd %d\n", r, errno == 0);
	e = (wchar_t *)L"x"; errno = 0;
	u = wcstoumax(L"zz", &e, 36);
	printf("E %ju %d\n", u, errno == 0);
	e = (wchar_t *)L"x"; errno = 0;
	u = wcstoumax(L"-1", &e, 10);
	printf("F %ju %d\n", u, errno == 0);
	e = (wchar_t *)L"x"; errno = 0;
	r = wcstoimax(L"9223372036854775808", &e, 10);
	printf("G %jd %d\n", r, errno == ERANGE);
	return 0;
}
