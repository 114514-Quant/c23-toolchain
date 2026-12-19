// FEATURES: pp.pragma-op
// ORACLE: any
// C23 6.10.11p1: an empty string literal destringizes to no tokens, so
// _Pragma("") is a valid no-op.
#include <stdio.h>
_Pragma("")
int main(void) {
  puts("ok");
  return 0;
}
