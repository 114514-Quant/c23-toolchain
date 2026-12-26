// FEATURES: lang.type.promotion
// MODE: run
#include <stdio.h>
int main(void) {
  char c = 1;
  printf("%d\n", (int)sizeof(1 ? c : (char)2)); /* 4: both promoted to int */
  printf("%d\n", 1 ? c : (char)2);              /* 1 */
  short s = 2;
  printf("%d\n", (int)sizeof(1 ? s : (short)3)); /* 4 */
  printf("%d\n", 1 ? s : (short)3);              /* 2 */
  return 0;
}
