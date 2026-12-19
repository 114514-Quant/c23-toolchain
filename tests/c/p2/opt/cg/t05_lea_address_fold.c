// t05_lea_address_fold: address computations lea can fold (base + index*scale + disp)
// taken through pointers, struct fields and pointer differences.
#include <stdio.h>
// FEATURES: lang.expr.member lang.expr.pointer-arith lang.expr.subscript lang.decl.struct lang.opt.loop
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
struct P { long x, y; };
static struct P table[16];
int main(void) {
  for (int i = 0; i < 16; i++) { table[i].x = 3 * i; table[i].y = 7 * i + 1; }
  long *base = &table[0].x;
  long *p = &table[3].x;
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    long *q = p + 2 * i;
    struct P *sp = &table[i] + 2;
    sum += *q + sp->y + (long)(q - base);
  }
  long *py = &table[5].y;
  long *px2 = &table[2].x + 4;
  printf("%ld %ld %ld %ld\n", sum, (long)(py - base), *px2, table[15].y);
  return 0;
}
