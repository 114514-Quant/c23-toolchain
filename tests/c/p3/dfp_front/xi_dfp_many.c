// p3/dfp_front/xi_dfp_many: nine _Decimal64 arguments in both directions —
// c23cc caller -> assembly callee (d64_sum9) and assembly caller (run9) ->
// c23cc callee (chk9).  The ninth argument travels on the stack.
// FILES: aux/xa_dfp_many.s
#include <stdio.h>

extern _Decimal64 d64_sum9(_Decimal64 a1, _Decimal64 a2, _Decimal64 a3,
			   _Decimal64 a4, _Decimal64 a5, _Decimal64 a6,
			   _Decimal64 a7, _Decimal64 a8, _Decimal64 a9);
extern int run9(void);

int chk9(_Decimal64 a1, _Decimal64 a2, _Decimal64 a3,
	 _Decimal64 a4, _Decimal64 a5, _Decimal64 a6,
	 _Decimal64 a7, _Decimal64 a8, _Decimal64 a9)
{
	return a1 == 1.0dd && a2 == 2.0dd && a3 == 3.0dd &&
	       a4 == 4.0dd && a5 == 5.0dd && a6 == 6.0dd &&
	       a7 == 7.0dd && a8 == 8.0dd && a9 == 9.0dd;
}

int main(void)
{
	_Decimal64 s = d64_sum9(1.0dd, 2.0dd, 3.0dd, 4.0dd, 5.0dd, 6.0dd,
				7.0dd, 8.0dd, 9.0dd);
	int ok = (s == 45.0dd) & (run9() == 1);

	printf("xi_dfp_many ok=%d\n", ok);
	return ok ? 0 : 1;
}
