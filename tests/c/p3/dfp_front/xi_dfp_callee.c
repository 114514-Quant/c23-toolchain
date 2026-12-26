// p3/dfp_front/xi_dfp_callee: c23cc main drives assembly callees taking
// decimal floating parameters in XMM registers (psABI) and returning
// decimal results — all three widths.
// FILES: aux/xa_dfp_callee.s
// FEATURES: lang.c23.decimal-float lang.func.prototype-conv lang.abi.sse
#include <stdio.h>

extern _Decimal32 d32_add(_Decimal32 a, _Decimal32 b);
extern _Decimal64 d64_add(_Decimal64 a, _Decimal64 b);
extern _Decimal128 d128_sub(_Decimal128 a, _Decimal128 b);

int main(void)
{
	int ok = 1;

	ok &= d32_add(1.5df, 2.5df) == 4.0df;
	ok &= d64_add(1.5dd, 2.5dd) == 4.0dd;
	ok &= d128_sub(2.5dl, 0.5dl) == 2.0dl;
	ok &= d32_add(-1.5df, 0.5df) == -1.0df;
	printf("xi_dfp_callee ok=%d\n", ok);
	return ok ? 0 : 1;
}
