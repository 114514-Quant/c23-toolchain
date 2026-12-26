// FEATURES: lang.stmt.if
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 3;
  if (x > 0)
    printf("positive\n");
  if (x < 0)
    printf("negative\n");
  if (x == 3)
    printf("three\n");
  return 0;
}
