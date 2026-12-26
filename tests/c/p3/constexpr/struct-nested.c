// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
struct Inner { int a; int b; };
struct Outer { struct Inner in; int c; };
constexpr struct Outer O = { { 5, 7 }, 11 };
int t[O.in.a + O.in.b];
int main(void) {
  printf("%d %d %d %zu\n", O.in.a, O.in.b, O.c, sizeof t / sizeof t[0]);
  return 0;
}
