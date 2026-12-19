// FEATURES: lang.stmt.if
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 5;
  /* dangling else binds to the nearest if */
  if (x > 0)
    if (x > 10)
      printf("big\n");
    else
      printf("small-but-positive\n");
  /* else-if chain */
  if (x == 1)
    printf("one\n");
  else if (x == 5)
    printf("five\n");
  else
    printf("other\n");
  return 0;
}
