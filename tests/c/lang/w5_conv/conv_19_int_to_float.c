// FEATURES: lang.type.float-conv
// MODE: run
// ORACLE: any
// 6.3.1.4: integer to real floating: nearest representable value
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)((float)16777217 == 16777216.0f));
  printf("%d\n", (int)((float)16777216 == 16777216.0f));
  printf("%d\n", (int)((float)16777215 == 16777215.0f));
  printf("%d\n", (int)((double)9007199254740993LL == 9007199254740992.0));
  printf("%d\n", (int)((float)3 == 3.0f));
  printf("%d\n", (int)((float)-7 == -7.0f));
  return 0;
}
