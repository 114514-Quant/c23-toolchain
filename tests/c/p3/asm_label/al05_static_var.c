#include <stdio.h>
// FEATURES: lang.gnu.alt-keywords lang.gnu.asm-basic
// ORACLE: gcc
// a block-scope static object renamed; inline asm reads it under the new symbol.
int main(void) {
  static int svar __asm__("al05_svar_renamed") = 3;
  svar += 1;
  int r;
  __asm__ ("movl al05_svar_renamed(%%rip), %0" : "=r"(r));
  printf("%d\n", r);
  return 0;
}
