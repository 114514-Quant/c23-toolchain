// FEATURES: lang.diag.unused
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: unused
// A parameter that is only used through the va_ macros is used: va_arg and
// va_copy read their va_list argument.
#include <stdarg.h>
int f(va_list ap) { return va_arg(ap, int); }
int g(va_list ap) { va_list aq; va_copy(aq, ap); int x = va_arg(aq, int); va_end(aq); return x; }
