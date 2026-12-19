// FEATURES: lang.expr.const-expr lang.expr.cast
// Casts in integer constant expressions; float constants as cast operands
#include <stdio.h>
int a[(int)3.9];
int b[(int)'A'];
int c[(unsigned char)-1];
int d[(short)5];
int e[(long)7];
int main(void) {
  _Static_assert((int)3.9 == 3, "f2i");
  _Static_assert((int)'A' == 65, "c2i");
  _Static_assert((unsigned char)-1 == 255, "uc");
  _Static_assert((short)-1 == -1, "s");
  _Static_assert((int)(char)1 == 1, "c");
  printf("%zu %zu %zu %zu %zu\n",
         sizeof a / sizeof *a, sizeof b / sizeof *b, sizeof c / sizeof *c,
         sizeof d / sizeof *d, sizeof e / sizeof *e);
  return 0;
}
