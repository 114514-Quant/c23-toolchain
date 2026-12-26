// FEATURES: lang.init.struct lang.init.designated
// ORACLE: any
#include <stdio.h>
struct Inner { int a, b; };
struct Outer { struct Inner in; int c; };
int main(void) {
  struct Outer o = {.c = 3, .in = {.b = 2}};
  printf("%d %d %d %d\n", o.in.a, o.in.b, o.c, o.in.b * 10 + o.c);
  return 0;
}
