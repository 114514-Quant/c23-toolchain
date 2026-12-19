// FEATURES: pp.pragma
// ORACLE: any
#include <stdio.h>
#pragma STDC FP_CONTRACT OFF
#pragma STDC CX_LIMITED_RANGE ON
int main(void) {
  puts("stdc pragma ok");
  return 0;
}
