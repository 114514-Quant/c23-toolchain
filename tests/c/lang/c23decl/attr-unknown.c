// FEATURES: lang.decl.attributes
// MODE: run
// ORACLE: any
#include <stdio.h>
[[foo_bar_baz]] int g = 1;
struct [[qwerty]] S { [[uiop]] int x; };
int main(void) {
  struct S s = { 2 };
  printf("%d %d\n", g, s.x);
  return 0;
}
