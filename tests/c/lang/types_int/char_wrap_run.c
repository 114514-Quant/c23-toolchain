// FEATURES: lang.type.char-signed
// MODE: run
#include <stdio.h>
int main(void) {
  char c = 127;
  c = c + 1; /* int 128 -> char -128 */
  printf("%d\n", (int)c);
  c = c - 1; /* -129 -> 127 */
  printf("%d\n", (int)c);
  return 0;
}
