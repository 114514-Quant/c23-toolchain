// FEATURES: lang.gnu.typeof
// MODE: run
// __typeof__ preserves the operand's qualifiers: a const-qualified lvalue yields const int.
#include <stdio.h>

int main(void) {
  const int ci = 5;
  int ni = 6;
  __typeof__(ci) a = 7;        /* const int */
  __typeof__(ni) b = 8;        /* int */
  printf("%d %d\n", a, b);
  printf("%zu %zu\n", sizeof(__typeof__(ci)), sizeof(__typeof__(ni)));
  __typeof__(ni) *pn = &ni;
  __typeof__(ci) *pc = &ci;
  printf("%d %d\n", *pn, *pc);
  return 0;
}
