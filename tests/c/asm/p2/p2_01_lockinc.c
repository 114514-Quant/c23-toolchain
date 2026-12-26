// asm/p2/p2_01: lock inc/dec/add prefixes on a C global
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call lang.expr.assign libc.stdio.printf
// FILES: aux/p2_01.s
#include <stdio.h>
extern long p2_counter;
extern void p2_inc(void);
extern void p2_dec(void);
extern void p2_add(long v);
int main(void) {
  printf("%ld\n", p2_counter);
  p2_inc();
  p2_inc();
  p2_inc();
  printf("%ld\n", p2_counter);
  p2_dec();
  printf("%ld\n", p2_counter);
  p2_add(100);
  printf("%ld\n", p2_counter);
  p2_counter = 5;
  p2_inc();
  printf("%ld\n", p2_counter);
  return 0;
}
