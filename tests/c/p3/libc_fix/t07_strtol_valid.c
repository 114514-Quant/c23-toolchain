/* PH3-LIBCFIX: strtol family regression - valid bases and overflow clamps
 * must behave exactly as before the invalid-base fix. */
// FEATURES: libc.stdlib.strtol libc.errno.errno
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
	char *e;
	long r;
	unsigned long u;

	errno = 0; r = strtol("  -0x1f", &e, 16);
	printf("A %ld %d %d\n", r, errno == 0, *e == 0);
	errno = 0; r = strtol("0777", &e, 0);
	printf("B %ld %d %d\n", r, errno == 0, *e == 0);
	errno = 0; r = strtol("zz", &e, 36);
	printf("C %ld %d %d\n", r, errno == 0, *e == 0);
	errno = 0; r = strtol("  +12", &e, 3);
	printf("D %ld %d %d\n", r, errno == 0, *e == 0);
	errno = 0; r = strtol("99999999999999999999", &e, 10);
	printf("E %ld %d %d\n", r, errno == ERANGE, *e == 0);
	errno = 0; r = strtol("-99999999999999999999", &e, 10);
	printf("F %ld %d %d\n", r, errno == ERANGE, *e == 0);
	errno = 0; u = strtoul("-1", &e, 10);
	printf("G %lu %d %d\n", u, errno == 0, *e == 0);
	errno = 0; u = strtoul("18446744073709551616", &e, 10);
	printf("H %lu %d %d\n", u, errno == ERANGE, e != (char *)0);
	errno = 0; r = strtol("12", (char **)0, 37);
	printf("I %ld %d\n", r, errno == EINVAL);
	return 0;
}
