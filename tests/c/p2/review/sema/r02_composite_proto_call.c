// FEATURES: lang.std.nonproto-decl lang.func.prototype-conv lang.type.compat
// MODE: run
// CFLAGS: -std=c11
// After `int f(); int f(int);` the composite type is the prototyped one (C11
// 6.7.6.3p15, 6.2.7p3), so a later call converts its argument to int (1.5 -> 1)
// instead of passing a double.
#include <stdio.h>
int f();
int f(int a);
int main(void) {
  printf("%d\n", f(1.5));
  return 0;
}
int f(int a) { return a; }
