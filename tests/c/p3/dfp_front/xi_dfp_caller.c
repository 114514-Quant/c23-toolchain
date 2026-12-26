// p3/dfp_front/xi_dfp_caller: assembly caller (aux/xa_dfp_caller.s) drives
// c23cc-compiled callees taking decimal floating parameters in XMM
// registers and returning decimal results — all three widths.
// FILES: aux/xa_dfp_caller.s
// FEATURES: lang.c23.decimal-float lang.func.prototype-conv lang.abi.sse
#include <stdio.h>

extern int run32(void);
extern int run64(void);
extern int run128(void);

_Decimal32 add32(_Decimal32 a, _Decimal32 b) { return a + b; }
_Decimal64 add64(_Decimal64 a, _Decimal64 b) { return a + b; }
_Decimal128 sub128(_Decimal128 a, _Decimal128 b) { return a - b; }

int eq32(_Decimal32 a, _Decimal32 b) { return a == b; }
int eq64(_Decimal64 a, _Decimal64 b) { return a == b; }
int eq128(_Decimal128 a, _Decimal128 b) { return a == b; }

int main(void)
{
	int ok = run32() & run64() & run128();

	printf("xi_dfp_caller ok=%d\n", ok);
	return ok ? 0 : 1;
}
