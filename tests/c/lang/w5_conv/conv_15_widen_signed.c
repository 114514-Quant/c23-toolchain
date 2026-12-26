// FEATURES: lang.type.int-conv
// MODE: run
// ORACLE: any
// 6.3.1.3: signed to wider signed: sign extension
#include <stdio.h>
int main(void) {
  printf("%ld\n", (long)-1);
  printf("%lld\n", (long long)(short)-1);
  printf("%d\n", (int)(char)-1);
  printf("%d\n", (int)(short)-1);
  printf("%d\n", (int)(signed char)-1);
  return 0;
}
