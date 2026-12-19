// r13: extended asm — memory operands ("m", "+m"), the "memory" clobber, and SSE operands
// ("x").  No floating printf: the double result is printed through an integer conversion.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  int mem = 41;
  __asm__ ("incl %0" : "+m" (mem));
  printf("%d\n", mem);              /* 42 */
  double a = 1.5, b = 2.5, r = 0;
  __asm__ ("movsd %1, %0\n\taddsd %2, %0" : "=x" (r) : "x" (a), "x" (b));
  printf("%d\n", (int)r);           /* 4 */
  int arr[2] = {1, 2};
  int t = 0;
  __asm__ volatile ("movl %1, %0" : "=r" (t) : "m" (arr) : "memory");
  printf("%d\n", t);                /* 1 */
  return 0;
}
