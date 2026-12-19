// FEATURES: lang.type.bool
// MODE: run
// ORACLE: any
// C23 6.2.5p7: bool can hold true and false; any nonzero value converts to true
#include <stdbool.h>
#include <stdio.h>
int main(void) {
  bool b = true;
  bool z = false;
  printf("%d %d\n", b, z);
  printf("%zu\n", sizeof(bool));
  b = 5;
  printf("%d\n", b);
  printf("%d\n", (int)(bool)0);
  return 0;
}
