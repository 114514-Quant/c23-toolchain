// FEATURES: lang.stmt.if
// MODE: run
#include <stdio.h>
int main(void) {
  int a = 1, b = 0;
  /* the else binds to the nearest unmatched if */
  if (a)
    if (b)
      printf("a&&b\n");
    else
      printf("a&&!b\n");
  if (a == 2)
    if (b == 2)
      printf("never\n");
  else
      printf("also never\n");
  /* braces change the binding */
  if (a == 2) {
    if (b == 2)
      printf("never2\n");
  } else
    printf("else of outer\n");
  return 0;
}
