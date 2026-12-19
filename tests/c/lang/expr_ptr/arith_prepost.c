// FEATURES: lang.expr.pointer-arith lang.expr.incdec
// MODE: run
#include <stdio.h>
int main(void) {
  int a[4] = {1, 2, 3, 4};
  int *q = a;
  int *q1 = ++q;
  int *q2 = q++;
  printf("%d %d\n", *q1, *q2);
  printf("%td\n", q - a);
  char buf[4] = {'a', 'b', 'c', 0};
  char *p = buf;
  char c0 = *p++;
  printf("%c %c\n", c0, *p);
  p = buf;
  char c1 = *++p;
  printf("%c %c\n", c1, *p);
  return 0;
}
