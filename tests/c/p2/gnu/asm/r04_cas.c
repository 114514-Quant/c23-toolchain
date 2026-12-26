// MODE: run
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  /* lock cmpxchg: compare-and-swap with "+a" as the read-modify-write accumulator */
  long v = 100, old = 100, nv = 999;
  __asm__ volatile ("lock cmpxchgq %2, %1"
                    : "+a"(old), "+m"(v)
                    : "r"(nv)
                    : "cc", "memory");
  printf("%ld %ld\n", old == 100, v);
  /* a failing CAS leaves the memory value in %rax untouched */
  long old2 = 5;
  __asm__ volatile ("lock cmpxchgq %2, %1"
                    : "+a"(old2), "+m"(v)
                    : "r"(7L)
                    : "cc", "memory");
  printf("%ld %ld\n", old2, v);
  return 0;
}
