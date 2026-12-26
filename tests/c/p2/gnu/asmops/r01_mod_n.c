// FEATURES: lang.gnu.asm-extended
// MODE: run
#include <stdio.h>
int main(void) {
  /* %n prints the negated constant with no '$': a memory displacement */
  long arr[4] = {11, 22, 33, 44};
  long *p = arr + 1;
  long v = 0;
  __asm__ ("movq %n1(%2), %0" : "=r"(v) : "n"(8L), "r"(p));
  long w = 0;
  __asm__ ("leaq %n1(%2), %0" : "=r"(w) : "n"(16L), "r"(p));
  printf("%ld %d\n", v, w == (long)p - 16);
  return 0;
}
