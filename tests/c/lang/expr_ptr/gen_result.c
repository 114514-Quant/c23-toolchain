// FEATURES: lang.expr.generic
// MODE: run
#include <stdio.h>
int main(void) {
  long v = _Generic(1L, long: 100, int: 200, default: 300);
  printf("%ld\n", v);
  printf("%d\n", _Generic(1, int: 5, default: 6) + _Generic(1L, int: 5, long: 6, default: 7));
  const char *s = _Generic(0, int: "zero", char *: "charp", default: "other");
  printf("%s\n", s);
  return 0;
}
