// FEATURES: lang.decl.flex-array lang.expr.assign lang.init.struct
// ORACLE: any
#include <stdio.h>

struct Rec { int key; int val; char tail[]; };

int main(void) {
  struct Rec a;
  a.key = 1;
  a.val = 2;
  struct Rec b;
  b = a; /* assignment copies the members before the flexible array */
  printf("%d %d\n", b.key, b.val);
  b.key = 9;
  printf("%d %d\n", a.key, b.key);
  return 0;
}
