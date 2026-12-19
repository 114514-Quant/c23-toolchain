// FEATURES: lang.expr.cast lang.expr.pointer-arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 0x41424344;
  /* char* alias of int object is allowed */
  unsigned char *p = (unsigned char *)&x;
  printf("%d\n", p[0]);   /* little-endian: 0x44 = 68 */
  printf("%d\n", p[3]);   /* 0x41 = 65 */
  /* void* round trip */
  void *v = &x;
  int *q = (int *)v;
  printf("%d\n", *q == x);
  /* cast pointer to integer type large enough (uintptr_t via unsigned long) */
  unsigned long addr = (unsigned long)(void *)&x;
  printf("%d\n", (int *)(void *)addr == &x);
  /* null pointer constant via cast */
  int *n = (int *)0;
  printf("%d\n", n == 0);
  return 0;
}
