// FEATURES: lang.decl.attributes
// MODE: run
// C23 6.7.13: unknown attributes are ignored; the program remains valid.
// ORACLE: any
#include <stdio.h>
[[foo_bar_baz]] int g = 1;
[[vendor_attr(1, "two", x)]] int h = 2;
struct [[qwerty]] S { [[uiop]] int x; };
int main(void) {
  struct S s = { 3 };
  printf("%d %d %d\n", g, h, s.x);
  return 0;
}
