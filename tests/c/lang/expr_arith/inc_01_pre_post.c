// FEATURES: lang.expr.incdec
// ORACLE: any
#include <stdio.h>
int main(void) {
  int i = 5;
  printf("%d\n", i++);   /* 5 */
  printf("%d\n", i);     /* 6 */
  printf("%d\n", ++i);   /* 7 */
  printf("%d\n", i--);   /* 7 */
  printf("%d\n", --i);   /* 5 */
  /* in expressions */
  int a = 3;
  int b = a++ + 10;
  printf("%d %d\n", a, b);   /* 4 13 */
  int c = 2;
  int d = ++c * 3;
  printf("%d %d\n", c, d);   /* 3 9 */
  /* unsigned and char */
  unsigned u = 4294967295u;
  u++;
  printf("%u\n", u);         /* 0 */
  char ch = 126;
  ch++;
  printf("%d\n", ch);        /* 127 */
  return 0;
}
