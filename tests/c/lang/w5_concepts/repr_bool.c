// FEATURES: lang.type.bool
// MODE: run
// 6.2.5p9-10 - bool, true and false
#include <stdbool.h>
#include <stdio.h>
int main(void) {
  bool b = true;
  printf("%d %d %d %d %d\n", (int)sizeof(bool), b == 1, (bool)2 == 1,
         !false == true, (bool)0 == false);
  return 0;
}
