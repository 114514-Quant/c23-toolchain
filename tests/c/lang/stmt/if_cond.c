// FEATURES: lang.stmt.if
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0, n = 0;
  /* condition may have side effects */
  if ((i = 5) > 3)
    n++;
  printf("n=%d i=%d\n", n, i);
  /* comma expression as condition */
  if (i = 0, i + 1)
    printf("taken\n");
  else
    printf("not taken\n");
  /* scalar conversions in the condition */
  if (0.0)
    printf("no\n");
  if (0.5)
    printf("yes\n");
  if ("")
    printf("str\n");
  if (&n)
    printf("ptr\n");
  return 0;
}
