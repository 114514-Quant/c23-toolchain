/* PH3-LIBCFIX: %Le/%Lg/%Lf of LDBL_MIN (exponent -4932) used to segfault by
 * overrunning a stack buffer in the exact decimal expansion. */
// FEATURES: libc.stdio.printf libc.float.LDBL_MIN
#include <float.h>
#include <stdio.h>
int main(void)
{
	printf("[%Le]\n", LDBL_MIN);
	printf("[%Lg]\n", LDBL_MIN);
	printf("[%Lf]\n", LDBL_MIN);
	printf("[%.15Le]\n", LDBL_MIN);
	printf("[%.4940Lf]\n", LDBL_MIN);
	printf("[%Le]\n", 1e-4900L);
	printf("[%Lg]\n", 1e-4900L);
	return 0;
}
