// PH3-LIBCFIX2: wcstoimax/wcstoumax with an invalid base must behave like
// the narrow functions: return 0, set errno = EINVAL, *endptr == nptr.
// The wide parsers live in the same file but on their own code path
// (wcstox), so the EINVAL fix must cover them too.
// FEATURES: libc.inttypes.wcstoimax libc.inttypes.wcstoumax libc.errno.errno
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stddef.h>

static const wchar_t s[] = L"42rest";

int main(void)
{
	wchar_t *e;
	intmax_t r;
	uintmax_t u;
	const int bad_bases[] = { 1, 37, -1, INT_MIN };

	for (int i = 0; i < 4; i++) {
		e = (wchar_t *)s; errno = 42;
		r = wcstoimax(s, &e, bad_bases[i]);
		printf("wimax b=%d: %jd %d %d\n", bad_bases[i], r,
		       errno == EINVAL, e == s);
		e = (wchar_t *)s; errno = 42;
		u = wcstoumax(s, &e, bad_bases[i]);
		printf("wumax b=%d: %ju %d %d\n", bad_bases[i], u,
		       errno == EINVAL, e == s);
	}
	return 0;
}
