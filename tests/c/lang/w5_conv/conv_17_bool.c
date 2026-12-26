// FEATURES: lang.type.bool
// MODE: run
// ORACLE: any
// 6.3.1.2: any scalar to _Bool: zero is false, everything else true
#include <stdio.h>
int main(void) {
  printf("%d\n", (_Bool)0);
  printf("%d\n", (_Bool)1);
  printf("%d\n", (_Bool)2);
  printf("%d\n", (_Bool)-1);
  printf("%d\n", 1 == (_Bool)2);
  printf("%d\n", (_Bool)0 == 0);
  return 0;
}
