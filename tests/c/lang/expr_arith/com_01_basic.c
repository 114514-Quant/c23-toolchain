// FEATURES: lang.expr.comma
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* comma yields the value of the right operand */
  int x = (1, 2, 3);
  printf("%d\n", x);
  /* left operand evaluated first */
  int a = 0;
  int y = (a = 5, a + 2);
  printf("%d %d\n", a, y);
  /* comma has lowest precedence, lower than assignment */
  int b;
  b = 1, 2;              /* (b = 1), 2 */
  printf("%d\n", b);
  /* nested commas */
  int c = (1, (2, 3));
  printf("%d\n", c);
  /* comma in return */
  return (printf("done\n"), 0);
}
