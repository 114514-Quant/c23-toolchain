// MODE: run
// CFLAGS: -std=c17
// ORACLE: none
// FIX-P2-MAN103: __STDC_IEC_60559_DFP__ is not predefined before C23 (-std=c17), although the
// decimal types stay available there as an extension (__DEC32_MANT_DIG__).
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
