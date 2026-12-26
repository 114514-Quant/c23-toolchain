/* Source of the checked-in aux/xa_varargs.s helpers: decimal floating
 * values in a variable argument list, as a DFP-capable gcc would compile
 * it (gcc -O0 -S -mabi=sysv). */
_Decimal64 vsum(int n, ...)
{
	va_list ap;
	_Decimal64 a, b, c;

	va_start(ap, n);
	a = va_arg(ap, _Decimal64);
	b = va_arg(ap, _Decimal64);
	c = va_arg(ap, _Decimal64);
	va_end(ap);
	return a + b + c;
}
