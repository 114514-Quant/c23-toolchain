// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 10, y = 7, r = 0;
  __asm__ ("movl %1, %0\n\taddl %2, %0" : "=r"(r) : "r"(x), "r"(y));
  int s = 0;
  __asm__ ("movl %1, %0\n\tsubl %2, %0" : "=r"(s) : "r"(100), "r"(58));
  long a = 1000L, b = 2000L, t = 0;
  __asm__ ("movq %1, %0\n\taddq %2, %0" : "=r"(t) : "r"(a), "r"(b));
  printf("%d %d %ld\n", r, s, t);
  return 0;
}
