/* PH3-LIBCFIX: %Le/%Lg/%Lf/%La of LDBL_MAX
 * used to print garbage digits ("e+a32") because put_exp kept 3 digits. */
// FEATURES: libc.stdio.printf libc.float.LDBL_MAX
#include <float.h>
#include <stdio.h>
int main(void)
{
	printf("[%Le]\n", LDBL_MAX);
	printf("[%Lg]\n", LDBL_MAX);
	printf("[%Lf]\n", LDBL_MAX);
	printf("[%.15Le]\n", LDBL_MAX);
	printf("[%.0Le]\n", LDBL_MAX);
	printf("[%.0Lf]\n", LDBL_MAX);
	printf("[%La]\n", LDBL_MAX);
	printf("[%Le]\n", 1e4932L);
	printf("[%Lg]\n", 1e4000L);
	return 0;
}
