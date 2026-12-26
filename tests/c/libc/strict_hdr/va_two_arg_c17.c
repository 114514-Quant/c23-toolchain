/* C17 two-argument va_start under -std=c17 -pedantic-errors: variadic sum, a variadic forwarder
   through va_copy, and a double argument (ELEC-500 MAN120 regression for <stdarg.h>). */
// FEATURES: libc.stdarg.va_list libc.stdarg.va_start libc.stdarg.va_arg libc.stdarg.va_end lang.func.varargs lang.diag.pedantic
// MODE: run
// CFLAGS: -std=c17 -pedantic-errors
#include <stdarg.h>
#include <stdio.h>
static int vsum(int n, va_list ap) { int t = 0; for (int i = 0; i < n; i++) t += va_arg(ap, int); return t; }
static int sum(int n, ...) {
    va_list ap, cp;
    va_start(ap, n);
    va_copy(cp, ap);
    int a = vsum(n, ap), b = vsum(n, cp);
    va_end(cp);
    va_end(ap);
    return a == b ? a : -1;
}
static double dsum(int n, ...) {
    va_list ap; double t = 0;
    va_start(ap, n);
    for (int i = 0; i < n; i++) t += va_arg(ap, double);
    va_end(ap);
    return t;
}
int main(void) {
    printf("%d %d %g\n", sum(0), sum(4, 1, 2, 3, -4), dsum(3, 0.5, -0.0, 1e300));
    return 0;
}
