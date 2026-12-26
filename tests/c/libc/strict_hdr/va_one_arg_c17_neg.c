/* Negative: the one-argument va_start is C23-only; under -std=c17 the classic macro takes exactly
   two arguments, so this must not compile (ELEC-500 MAN120). */
// FEATURES: libc.stdarg.va_start lang.func.varargs lang.diag.pedantic
// MODE: compile-fail
// CFLAGS: -std=c17
// ORACLE: none
#include <stdarg.h>
int f(int n, ...) { va_list ap; va_start(ap); int r = va_arg(ap, int) + n; va_end(ap); return r; }
int main(void) { return f(1, 2) == 3 ? 0 : 1; }
