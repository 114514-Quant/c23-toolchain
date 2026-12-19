// asm/p2_16: xchg spinlock acquire/release with pause
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call lang.expr.assign libc.stdio.printf
// FILES: aux/p2_16.s
#include <stdio.h>
extern long p2_lock;
extern long p2_acquire(void);
extern void p2_release(void);
int main(void) {
  printf("%ld\n", p2_lock);
  printf("%ld\n", p2_acquire());
  printf("%ld\n", p2_lock);
  p2_release();
  printf("%ld\n", p2_lock);
  printf("%ld\n", p2_acquire());
  p2_release();
  printf("%ld\n", p2_lock);
  return 0;
}
