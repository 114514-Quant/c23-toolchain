/* Annex F conformance macros, C23 dialect (ELEC-500 MAN116, plan A; RO-AF2 ELEC-769).  F.1p3: an
   implementation that defines __STDC_IEC_60559_BFP__ to 202311L also defines __STDC_IEC_559__ to 1.
   float and double are IEC 60559 binary32/binary64; long double is the x87 extended format, a
   non-IEC 60559 extension (F.2p1), so LDBL_IS_IEC_60559 stays 0.  The decimal macro is unchanged.
   No oracle: glibc's stdc-predef.h gives gcc __STDC_IEC_60559_BFP__ 201404L. */
// FEATURES: pp.predef-std libc.float.FLT_IS_IEC_60559 libc.float.DBL_IS_IEC_60559 libc.float.LDBL_IS_IEC_60559
// ORACLE: none
#include <float.h>
#ifndef __STDC_IEC_559__
#error "__STDC_IEC_559__ must be defined"
#endif
#ifndef __STDC_IEC_60559_BFP__
#error "__STDC_IEC_60559_BFP__ must be defined in C23"
#endif
#if __STDC_IEC_559__ != 1
#error "__STDC_IEC_559__ must be 1"
#endif
#if __STDC_IEC_60559_BFP__ != 202311L
#error "__STDC_IEC_60559_BFP__ must be 202311L"
#endif
#if !defined(__STDC_IEC_60559_DFP__) || __STDC_IEC_60559_DFP__ != 202311L
#error "__STDC_IEC_60559_DFP__ must stay 202311L"
#endif
int main(void)
{
    if (FLT_IS_IEC_60559 != 1 || DBL_IS_IEC_60559 != 1) return 1;
    if (LDBL_IS_IEC_60559 != 0) return 2;          /* non-IEC extension, not claimed */
    if (sizeof(long double) != 16 || LDBL_MANT_DIG != 64) return 3;
    return 0;
}
