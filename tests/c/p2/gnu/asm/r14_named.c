// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  /* named operands %[name] */
  int x = 0;
  __asm__ ("movl %[val], %[out]\n\taddl %[inc], %[out]"
           : [out] "=r"(x)
           : [val] "r"(40), [inc] "i"(2));
  printf("%d\n", x);
  return 0;
}
