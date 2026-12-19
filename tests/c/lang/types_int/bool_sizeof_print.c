// FEATURES: lang.type.bool lang.type.promotion
// MODE: run
#include <stdbool.h>
#include <stdio.h>
int main(void) {
  bool b = true;
  printf("%d\n", b + b);           /* 2 */
  printf("%d\n", b * 3);           /* 3 */
  printf("%d\n", b - 1);           /* 0 */
  printf("%d\n", (int)sizeof(b + b)); /* 4: promotes to int */
  printf("%d\n", (int)sizeof(b));  /* 1 */
  bool c = false;
  printf("%d\n", c + 5);           /* 5 */
  return 0;
}
