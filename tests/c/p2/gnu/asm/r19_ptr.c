// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  /* pointers as register operands, indirect loads and stores */
  int x = 0;
  int *pp = &x;
  __asm__ ("movl $77, (%0)" :: "r"(pp) : "memory");
  int y = 0;
  __asm__ ("movl (%1), %0" : "=r"(y) : "r"(pp));
  int arr[3] = { 10, 20, 30 };
  int *q = arr + 1;
  int v = 0;
  __asm__ ("movl (%1), %0" : "=r"(v) : "r"(q));
  printf("%d %d\n", y, v);
  return 0;
}
