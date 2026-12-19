// FEATURES: pp.pragma
// ORACLE: any
// C23 6.10.9p1: #pragma STDC FP_CONTRACT is a standard pragma; ON and OFF are
// both accepted and do not change the observable behavior here.
#include <stdio.h>
#pragma STDC FP_CONTRACT OFF
#pragma STDC FP_CONTRACT ON
int main(void) {
  puts("ok");
  return 0;
}
