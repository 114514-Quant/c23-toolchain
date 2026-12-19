// FEATURES: pp.line
// ORACLE: any
// C23 6.10.6: the digit-sequence shall be between 1 and 2147483647; both ends are valid.
#include <stdio.h>
int main(void) {
#line 1
  if (__LINE__ != 1) { puts("low"); return 1; }
#line 2147483647
  if (__LINE__ != 2147483647) { puts("high"); return 2; }
  puts("ok");
  return 0;
}
