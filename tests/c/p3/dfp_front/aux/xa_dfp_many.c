/* Source of the checked-in aux/xa_dfp_many.s helpers: nine _Decimal64
 * arguments in both directions, as a DFP-capable gcc would compile it
 * (gcc -O0 -S -mabi=sysv). */
extern int chk9(_Decimal64 a1, _Decimal64 a2, _Decimal64 a3,
		_Decimal64 a4, _Decimal64 a5, _Decimal64 a6,
		_Decimal64 a7, _Decimal64 a8, _Decimal64 a9);

_Decimal64 d64_sum9(_Decimal64 a1, _Decimal64 a2, _Decimal64 a3,
		    _Decimal64 a4, _Decimal64 a5, _Decimal64 a6,
		    _Decimal64 a7, _Decimal64 a8, _Decimal64 a9)
{
	return a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9;
}

int run9(void)
{
	return chk9(1.0dd, 2.0dd, 3.0dd, 4.0dd, 5.0dd,
		    6.0dd, 7.0dd, 8.0dd, 9.0dd);
}
