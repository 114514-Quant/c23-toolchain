// FEATURES: lang.expr.comma lang.stmt.for-decl
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* comma in for init and increment */
  int i, j;
  int count = 0;
  for (i = 0, j = 10; i < j; i++, j--)
    count++;
  printf("%d %d %d\n", i, j, count);
  /* comma sequencing in loop body */
  int s = 0;
  for (int k = 0; k < 5; s += k, k++)
    ;
  printf("%d\n", s);   /* 0+1+2+3+4 = 10 */
  /* comma with function calls */
  int last = (printf("a"), printf("b"), 7);
  printf(" %d\n", last);
  return 0;
}
