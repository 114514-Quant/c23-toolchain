// PH3-LIBCFIX2: strtoimax/strtoumax with an invalid base (not 0, outside
// 2..36) must return 0, set errno = EINVAL and leave *endptr at nptr.
// errno is preset to 42 before each call: the EINVAL write must overwrite
// whatever the caller had.  A valid base must not touch errno.
// (glibc 2.34 probe: return 0, errno 22, endptr untouched; our spec also
// points *endptr at nptr, which the pre-initialised endptr guarantees.)
// FEATURES: libc.inttypes.strtoimax libc.inttypes.strtoumax libc.errno.errno
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>

static const char s[] = "42rest";

int main(void)
{
	char *e;
	intmax_t r;
	uintmax_t u;
	const int bad_bases[] = { 1, 37, -1, INT_MIN };

	for (int i = 0; i < 4; i++) {
		e = (char *)s; errno = 42;
		r = strtoimax(s, &e, bad_bases[i]);
		printf("imax b=%d: %jd %d %d\n", bad_bases[i], r,
		       errno == EINVAL, e == s);
		e = (char *)s; errno = 42;
		u = strtoumax(s, &e, bad_bases[i]);
		printf("umax b=%d: %ju %d %d\n", bad_bases[i], u,
		       errno == EINVAL, e == s);
	}

	/* valid base: errno untouched (still the preset 0 here) */
	e = (char *)s; errno = 0;
	r = strtoimax(s, &e, 36);
	printf("imax b=36: %jd %d %d\n", r, errno == 0, e == s + 6);
	return 0;
}
