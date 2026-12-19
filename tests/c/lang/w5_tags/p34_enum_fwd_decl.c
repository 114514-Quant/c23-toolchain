// FEATURES: lang.type.enum-fixed lang.decl.tag-scope
// ORACLE: gcc
#include <stdio.h>

enum F : int;          /* forward declaration with fixed underlying type (C23) */

static enum F *gp;

enum F : int { A = 7, B = 9 };

int main(void) {
  enum F x = B;
  gp = &x;
  _Static_assert(sizeof(enum F) == sizeof(int), "size");
  printf("%d %d\n", (int)*gp, (int)sizeof(enum F));
  return 0;
}
