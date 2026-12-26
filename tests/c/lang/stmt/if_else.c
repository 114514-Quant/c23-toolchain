// FEATURES: lang.stmt.if
// MODE: run
#include <stdio.h>
int main(void) {
  int a = 5, b = 7;
  if (a > b)
    printf("a\n");
  else
    printf("b\n");
  if (a == 5)
    if (b == 6)
      printf("a5b6\n");
    else
      printf("a5\n");
  return 0;
}
