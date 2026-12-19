// FEATURES: lang.init.scalar lang.type.bool
// ORACLE: any
#include <stdio.h>
#include <stdbool.h>
int main(void) {
  bool b1 = 2;
  bool b2 = -1;
  bool b3 = 0;
  bool b4 = 256;
  bool b5 = 0.0;
  bool b6 = 0.5;
  bool b7 = true;
  _Bool b8 = 'a';
  printf("%d %d %d %d %d %d %d %d\n", b1, b2, b3, b4, b5, b6, b7, b8);
  printf("%d %d\n", (int)sizeof(bool), (int)sizeof b1);
  return 0;
}
