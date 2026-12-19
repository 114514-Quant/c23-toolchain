// FEATURES: lang.expr.generic
// MODE: run
#include <stdio.h>
#define T(x) _Generic((x), int: "int", long: "long", double: "double", char *: "charp", default: "other")
int main(void) {
  int i = 0; long l = 0; double d = 0; char *p = 0; unsigned u = 0; float f = 0;
  printf("%s %s %s\n", T(i), T(l), T(d));
  printf("%s %s\n", T(p), T(u));
  printf("%s %s\n", T(f), T(i + l));
  printf("%s\n", T('a'));
  printf("%s\n", T(1 + 1.0));
  printf("%s\n", T(sizeof 0));
  return 0;
}
