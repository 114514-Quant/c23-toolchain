// FEATURES: lang.gnu.alignof-expr lang.expr.sizeof
// MODE: run
#include <stdio.h>

struct S { char c; double d; };

int main(void) {
  int x;
  char c;
  double d;
  struct S s;
  printf("%zu %zu\n", __alignof__(x), __alignof__(c));
  printf("%zu %zu\n", __alignof__(d), __alignof__(s));
  printf("%zu\n", __alignof__(s.d));
  printf("%d\n", __alignof__(x) == _Alignof(int));
  printf("%d\n", __alignof__(d) == _Alignof(double));
  printf("%d\n", __alignof__(struct S) == _Alignof(struct S));
  return 0;
}
