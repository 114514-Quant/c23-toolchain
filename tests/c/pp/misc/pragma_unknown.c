// FEATURES: pp.pragma
// ORACLE: any
#include <stdio.h>
/* unrecognized pragmas are ignored */
#pragma totally_unknown_pragma with args
#pragma GCC diagnostic push
#pragma GCC diagnostic pop
int main(void) {
  puts("pragma ok");
  return 0;
}
