// FEATURES: lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  __asm__ ("movl %1, %0" : "=r"(a) : "i"(77));
  __asm__ ("movl %1, %0" : "=r"(b) : "n"(1234));
  long c = 0;
  __asm__ ("movabsq %1, %0" : "=r"(c) : "i"(1L << 40));
  int d = 5;
  /* "n" accepts any integer immediate; x86 "I" only covers 0..31 (shift counts) */
  __asm__ ("addl %1, %0" : "+r"(d) : "n"(9));
  printf("%d %d %ld %d\n", a, b, c, d);
  return 0;
}
