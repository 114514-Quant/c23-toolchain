// MODE: run
// ORACLE: none
// FIX-P2-MAN103: __STDC_IEC_60559_DFP__ is 202311L in the C23 dialects (§6.10.10.4: decimal
// floating types with the U3/D3 library); see f07 for the pre-C23 dialects.
// FEATURES: lang.c23.decimal-float pp.predefined
#include <stdio.h>

int main(void)
{
#ifdef __STDC_IEC_60559_DFP__
	printf("%ld\n", (long)__STDC_IEC_60559_DFP__);
#else
	puts("undefined");
#endif
	return 0;
}
