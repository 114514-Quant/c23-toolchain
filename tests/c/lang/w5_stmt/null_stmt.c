// FEATURES: lang.stmt.null
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0;
  int n = 0;
  for (i = 0; i < 3; i++)
    ; /* null statement as loop body */
  printf("i=%d\n", i);
  n = 0;
  while (n++ < 3)
    ; /* empty body */
  printf("n=%d\n", n);
  if (n == 4)
    printf("done\n");
  return 0;
}
