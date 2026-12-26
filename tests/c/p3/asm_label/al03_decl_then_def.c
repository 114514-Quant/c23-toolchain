// FEATURES: lang.gnu.alt-keywords lang.gnu.asm-basic
// ORACLE: gcc
// declare with a label, define without one: the definition keeps the label
// (GCC merge semantics); repeating the same label is not a conflict.
#include <stdio.h>
int al03_f(void) __asm__("al03_f_renamed");
int al03_f(void) __asm__("al03_f_renamed");
int al03_f(void) { return 5; }
int main(void) {
  int r1 = al03_f();
  int r2;
  __asm__ ("call al03_f_renamed; movl %%eax, %0" : "=r"(r2) :: "eax");
  printf("%d %d\n", r1, r2);
  return 0;
}
