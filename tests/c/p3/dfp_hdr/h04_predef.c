// ORACLE: none
// FIX-P2-MAN102: decimal predefined macros and the evaluation method; this
// implementation evaluates every decimal operation in its own type (method 0;
// GCC reports 2).
// FEATURES: lang.c23.decimal-float pp.predefined
#include <float.h>
#include <fenv.h>
#include <stdio.h>

int main(void)
{
	printf("BID %d EVAL %d %d\n", __DECIMAL_BID_FORMAT__, __DEC_EVAL_METHOD__, DEC_EVAL_METHOD);
	printf("%d %d %d %d %d\n", FE_DEC_TONEAREST, FE_DEC_DOWNWARD, FE_DEC_UPWARD,
	       FE_DEC_TOWARDZERO, FE_DEC_TONEARESTFROMZERO);
#ifdef __STDC_IEC_60559_DFP__
	puts("IEC_60559_DFP defined");
#else
	puts("IEC_60559_DFP not yet");
#endif
	return 0;
}
