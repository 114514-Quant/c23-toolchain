// FEATURES: lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  /* variable shift count must sit in %cl ("c" constraint) */
  unsigned long v = 1;
  __asm__ ("shlq %b1, %0" : "+r"(v) : "c"(12L));
  unsigned u = 0x80000000u;
  __asm__ ("addl $1, %k0" : "+r"(u) : : "cc");
  printf("%lu %u\n", v, u);
  return 0;
}
