// FEATURES: lang.decl.alignof lang.decl.struct lang.expr.sizeof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct A1 { char c; };
struct A2 { short s; };
struct A3 { int i; };
struct A4 { double d; };
struct A5 { char c; long double ld; };

int main(void) {
  _Static_assert(_Alignof(char) == 1, "a1");
  _Static_assert(_Alignof(short) == 2, "a2");
  _Static_assert(_Alignof(int) == 4, "a3");
  _Static_assert(_Alignof(long) == 8, "a4");
  _Static_assert(_Alignof(double) == 8, "a5");
  _Static_assert(_Alignof(void *) == 8, "a6");
  _Static_assert(_Alignof(struct A1) == 1, "s1");
  _Static_assert(_Alignof(struct A2) == 2, "s2");
  _Static_assert(_Alignof(struct A3) == 4, "s3");
  _Static_assert(_Alignof(struct A4) == 8, "s4");
  _Static_assert(_Alignof(struct A5) == 16, "s5");
  int x;
  printf("%d %d %d\n", (int)_Alignof(int), (int)_Alignof(double), (int)_Alignof x);
  return 0;
}
