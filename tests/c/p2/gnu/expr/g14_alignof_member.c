// g14: __alignof__ of members and of expressions of struct type
// FEATURES: lang.gnu.alignof-expr lang.decl.alignof
#include <stdio.h>
struct S { char c; int i; double d; };
int main(void) {
  struct S s;
  printf("%d %d %d\n", (int)__alignof__(s.c), (int)__alignof__(s.i), (int)__alignof__(s.d));
  printf("%d\n", (int)__alignof__(s));
  return 0;
}
