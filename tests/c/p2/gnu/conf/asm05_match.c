// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  /* matching constraint "0": output starts with the value of input 0 */
  int in = 21, out = 0;
  __asm__ ("movl %1, %0\n\taddl %1, %0" : "=r"(out) : "0"(in));
  long lin = 100L, lout = 0;
  __asm__ ("movq %1, %0\n\taddq %1, %0" : "=r"(lout) : "0"(lin));
  printf("%d %ld\n", out, lout);
  return 0;
}
