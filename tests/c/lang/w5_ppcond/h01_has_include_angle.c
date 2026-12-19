// FEATURES: pp.has-include
// MODE: run
// C23 6.10.2: __has_include(<...>) is 1 for an existing, 0 for a missing header
#include <stdio.h>
int main(void) {
#if __has_include(<stdio.h>)
  puts("angle-yes");
#endif
#if !__has_include(<no_such_header_w5.h>)
  puts("angle-no");
#endif
  return 0;
}
