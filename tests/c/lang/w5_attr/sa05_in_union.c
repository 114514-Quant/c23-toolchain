// FEATURES: lang.decl.static-assert
// C23 6.7.12: a static assertion may appear among the members of a union.
// ORACLE: any
#include <stdio.h>
union U {
  _Static_assert(1, "union member assert");
  int i;
  unsigned char b[4];
};
int main(void) {
  union U u;
  u.i = 65;
  printf("%d\n", u.i);
  return 0;
}
