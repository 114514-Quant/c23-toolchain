// FEATURES: lang.type.bitint
// MODE: compile-fail
// ORACLE: none
// DIAG: __builtin_va_arg of wide _BitInt is not supported
// va_arg of a wide _BitInt type is rejected.
#include <stdarg.h>
int f(int n, ...) {
  va_list ap;
  va_start(ap, n);
  _BitInt(128) x = __builtin_va_arg(ap, _BitInt(128));
  va_end(ap);
  return (int)(long long)x;
}
int main(void) { return f(1) == 0 ? 0 : 1; }
