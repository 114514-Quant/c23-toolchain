// p3/dfp_front/xi_varargs: decimal floating values in variable argument
// lists, both directions — c23cc caller -> assembly callee (vsum) and
// assembly caller (vtake_run) -> c23cc varargs callee (vtake).
// FILES: aux/xa_varargs.s
#include <stdio.h>
#include <stdarg.h>

extern _Decimal64 vsum(int n, ...);
extern long long vtake_run(void);

long long vtake(int n, ...)
{
	va_list ap;
	_Decimal64 a, b, c;

	va_start(ap, n);
	a = va_arg(ap, _Decimal64);
	b = va_arg(ap, _Decimal64);
	c = va_arg(ap, _Decimal64);
	va_end(ap);
	return (long long)(a + b + c);
}

int main(void)
{
	_Decimal64 s = vsum(3, 1.0dd, 2.0dd, 3.0dd);
	long long t = vtake_run();
	int ok = (s == 6.0dd) & (t == 6);

	printf("vtake_run=%lld\n", t);
	printf("xi_varargs ok=%d\n", ok);
	return ok ? 0 : 1;
}
