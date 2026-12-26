// g13: __alignof__ with a bare (unparenthesised) operand, like sizeof
// FEATURES: lang.gnu.alignof-expr lang.decl.alignof
#include <stdio.h>
struct S { char c; int i; };
int main(void) {
  int x;
  double d;
  struct S s;
  printf("%d %d %d\n", (int)__alignof__ x, (int)__alignof__ d, (int)__alignof__ s);
  printf("%d\n", (int)__alignof__ x + 1);
  return 0;
}
