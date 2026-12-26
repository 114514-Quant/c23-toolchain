// asm/p2/p2_08_fence.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_08.s
#include <stdio.h>
extern long p2_fval;
extern void p2_store_fence(long v);
extern long p2_load_fence(void);
extern void p2_barrier(void);
int main(void) {
  p2_store_fence(42);
  p2_barrier();
  printf("%ld\n", p2_load_fence());
  p2_store_fence(-5);
  printf("%ld\n", p2_load_fence());
  return 0;
}
