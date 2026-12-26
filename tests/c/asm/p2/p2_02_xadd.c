// asm/p2/p2_02: lock xadd = atomic fetch-and-add
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_02.s
#include <stdio.h>
extern long p2_acc;
extern long p2_fetch_add(long v);
int main(void) {
  printf("%ld\n", p2_acc);
  printf("%ld\n", p2_fetch_add(10));
  printf("%ld\n", p2_acc);
  printf("%ld\n", p2_fetch_add(7));
  printf("%ld\n", p2_acc);
  p2_acc = 1000;
  printf("%ld\n", p2_fetch_add(23));
  printf("%ld\n", p2_acc);
  return 0;
}
