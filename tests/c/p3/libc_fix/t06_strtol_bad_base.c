/* PH3-LIBCFIX: strtol family with an invalid base used to leave *overflow
 * unwritten, so callers returned LONG_MAX/ERANGE instead of 0/EINVAL.
 * endptr is pre-initialised to nptr: glibc leaves it untouched on EINVAL,
 * our implementation points it at nptr - both must agree here. */
// FEATURES: libc.stdlib.strtol libc.stdlib.strtoll libc.stdlib.strtoul libc.stdlib.strtoull libc.errno.errno
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

static const char s[] = "42rest";
static const char t[] = "42,rest";

int main(void)
{
	char *e;
	long r;
	long long ll;
	unsigned long ul;
	unsigned long long ull;

	e = (char *)s; errno = 0; r = strtol(s, &e, 37);
	printf("strtol 37: %ld %d %d\n", r, errno == EINVAL, e == s);
	e = (char *)s; errno = 0; r = strtol(s, &e, 1);
	printf("strtol 1:  %ld %d %d\n", r, errno == EINVAL, e == s);
	e = (char *)s; errno = 0; r = strtol(s, &e, -3);
	printf("strtol -3: %ld %d %d\n", r, errno == EINVAL, e == s);

	e = (char *)s; errno = 0; ll = strtoll(s, &e, 37);
	printf("strtoll 37: %lld %d %d\n", ll, errno == EINVAL, e == s);
	e = (char *)s; errno = 0; ul = strtoul(s, &e, 37);
	printf("strtoul 37: %lu %d %d\n", ul, errno == EINVAL, e == s);
	e = (char *)s; errno = 0; ull = strtoull(s, &e, 37);
	printf("strtoull 37: %llu %d %d\n", ull, errno == EINVAL, e == s);

	e = (char *)t; errno = 0; r = strtol(t, &e, 36);
	printf("strtol 36: %ld %d %d\n", r, errno == 0, e == t + 2);
	return 0;
}
