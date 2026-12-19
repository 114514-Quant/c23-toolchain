// FEATURES: lang.type.int-conv
// MODE: run
// ORACLE: any
// 6.3.1.3: unsigned to signed of same width: two's complement wrap
// (implementation-defined; gcc/clang/x86_64)
#include <stdio.h>
int main(void) {
  unsigned u = 4294967295u;
  printf("%d\n", (int)u);
  printf("%d\n", (int)2147483648u);
  printf("%d\n", (int)2147483649u);
  printf("%d\n", (int)0u);
  printf("%d\n", (int)1u);
  return 0;
}
