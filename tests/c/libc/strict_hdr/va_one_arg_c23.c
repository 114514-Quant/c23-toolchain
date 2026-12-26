/* C23 one-argument va_start (7.16.1.4) and the legacy two-argument form under
   -std=c23 -pedantic-errors (ELEC-500 MAN120). */
// FEATURES: libc.stdarg.va_list libc.stdarg.va_start libc.stdarg.va_arg libc.stdarg.va_end lang.func.varargs lang.diag.pedantic
// MODE: run
// CFLAGS: -std=c23 -pedantic-errors
// ORACLE: none
#include <stdarg.h>
#include <stdio.h>
static int one(int n, ...) { va_list ap; va_start(ap); int t = 0; for (int i = 0; i < n; i++) t += va_arg(ap, int); va_end(ap); return t; }
static int two(int n, ...) { va_list ap; va_start(ap, n); int t = 0; for (int i = 0; i < n; i++) t += va_arg(ap, int); va_end(ap); return t; }
int main(void) { printf("%d %d\n", one(3, 1, 2, 3), two(2, 40, 2)); return 0; }
