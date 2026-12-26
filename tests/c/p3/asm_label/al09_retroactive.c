#include <stdio.h>
// FEATURES: lang.gnu.alt-keywords lang.gnu.asm-basic
// ORACLE: gcc
// the label of a later declaration applies to earlier uses too (GCC merge).
int f(void);
int use(void) { return f(); }
int f(void) __asm__("al09_f_renamed");
int f(void) { return 9; }
int main(void) {
  int r1 = use();
  int r2;
  __asm__ ("call al09_f_renamed; movl %%eax, %0" : "=r"(r2) :: "eax");
  printf("%d %d\n", r1, r2);
  return 0;
}
