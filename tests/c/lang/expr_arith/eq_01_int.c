// FEATURES: lang.expr.equality
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 5, b = 5, c = 6;
  printf("%d\n", a == b);
  printf("%d\n", a == c);
  printf("%d\n", a != c);
  printf("%d\n", a != b);
  /* equality yields 0/1, usable in arithmetic */
  printf("%d\n", (a == b) + (a != c));
  /* equality with char */
  char ch = 'x';
  printf("%d\n", ch == 'x');
  printf("%d\n", ch == 120);
  printf("%d\n", ch != 'y');
  /* long equality */
  long l = 100000000000L;
  printf("%d\n", l == 100000000000L);
  printf("%d\n", l == 100000000001L);
  return 0;
}
