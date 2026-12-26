#ifdef __DEC32_MANT_DIG__
/* Quiet decimal comparisons behind the 7.12.17 macros isgreater, isgreaterequal,
 * isless, islessequal and islessgreater for _Decimal32/64/128 operands
 * (FIX-P2-MAN115).  Unordered operands (either one a NaN) give 0 without raising
 * FE_INVALID; the relational operator is only evaluated on ordered operands.
 * They live here rather than as static inline functions in <math.h> so that the
 * header carries no reference to the decimal runtime for programs that never
 * compare decimal values. */

#include <math.h>

#define DFM_QCMP(bits, name, expr)                                        \
	int __c23_##name##d##bits(_Decimal##bits x, _Decimal##bits y)     \
	{                                                                 \
		return !__c23_isunorderedd##bits(x, y) && (expr);         \
	}

#define DFM_QCMP_ALL(bits)                                                \
	DFM_QCMP(bits, isgreater, x > y)                                  \
	DFM_QCMP(bits, isgreaterequal, x >= y)                            \
	DFM_QCMP(bits, isless, x < y)                                     \
	DFM_QCMP(bits, islessequal, x <= y)                               \
	DFM_QCMP(bits, islessgreater, x < y || x > y)

DFM_QCMP_ALL(32)
DFM_QCMP_ALL(64)
DFM_QCMP_ALL(128)

#endif /* __DEC32_MANT_DIG__ */
