#include <stdio.h>
// FEATURES: lang.gnu.alt-keywords lang.gnu.asm-basic
// ORACLE: gcc
// the three spellings asm / __asm / __asm__ all introduce a label.
static int va asm("al08_va") = 1;
static int vb __asm("al08_vb") = 2;
static int vc __asm__("al08_vc") = 3;
int main(void) {
  int a, b, c;
  __asm__ ("movl al08_va(%%rip), %0\n\tmovl al08_vb(%%rip), %1\n\tmovl al08_vc(%%rip), %2"
           : "=r"(a), "=r"(b), "=r"(c));
  printf("%d %d %d\n", a, b, c);
  return 0;
}
