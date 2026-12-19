// FEATURES: lang.init.struct lang.init.designated
// ORACLE: any
#include <stdio.h>
struct S { int a, b, c; };
int main(void) {
  struct S s = {1, .c = 3};
  printf("%d %d %d\n", s.a, s.b, s.c);
  return 0;
}
