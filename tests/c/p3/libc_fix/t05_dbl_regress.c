/* PH3-LIBCFIX: double boundary values must not regress after the long double
 * fixes (3-digit exponents, subnormal doubles, %a). */
// FEATURES: libc.stdio.printf libc.float.DBL_MAX libc.float.DBL_TRUE_MIN
#include <float.h>
#include <stdio.h>
int main(void)
{
	printf("[%E]\n", DBL_MAX);
	printf("[%f]\n", DBL_MAX);
	printf("[%e]\n", DBL_MIN);
	printf("[%g]\n", DBL_MIN);
	printf("[%f]\n", DBL_MIN);
	printf("[%e]\n", DBL_TRUE_MIN);
	printf("[%a]\n", DBL_TRUE_MIN);
	printf("[%e]\n", 1e300);
	printf("[%g]\n", 1e-300);
	printf("[%f]\n", 1e-305);
	printf("[%g]\n", 1e-4);
	printf("[%g]\n", 1e-5);
	return 0;
}
