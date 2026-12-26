// FEATURES: lang.gnu.asm-extended
// MODE: run
#include <stdio.h>
static int tab[3] = {50, 60, 70};
int main(void) {
  /* the p operand's VALUE is the address: the template stores through
     the pointer, so dst itself is written (gcc: movl %edx, (%eax)) */
  int dst = 0, src = 42;
  __asm__ ("movl %1, %" "a0" : : "p"(&dst), "r"(src) : "memory");
  int ok1 = (dst == 42);
  /* an address constant folds like an i operand: the modifier prints
     sym+off(%rip) — (%rip) is added automatically, so the template must
     not repeat it */
  int v = 0;
  __asm__ ("movl %" "a1, %0" : "=r"(v) : "p"(&tab[2]));
  int ok2 = (v == 70);
  printf("%d %d\n", ok1, ok2);
  return 0;
}
