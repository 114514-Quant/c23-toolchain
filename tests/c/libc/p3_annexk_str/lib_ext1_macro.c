// FEATURES: libc.stdlib.bsearch_s
// ORACLE: none
/* K.3.1.1 / 6.10.10.3: an implementation that provides Annex K defines __STDC_LIB_EXT1__ as 201112L
   (FIX-P2-MAN61); the interfaces are declared only when __STDC_WANT_LIB_EXT1__ is 1 */
#include <stdio.h>
int main(void) {
#if !defined(__STDC_LIB_EXT1__)
	puts("undefined");
	return 1;
#else
	printf("%ld\n", (long)__STDC_LIB_EXT1__);
	return 0;
#endif
}
