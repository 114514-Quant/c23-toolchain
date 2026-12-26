// FEATURES: pp.has-include
// MODE: run
// C23 6.10.2: __has_include("...") resolves relative to the including file
#include <stdio.h>
int main(void) {
#if __has_include("aux/qa.h")
  puts("quote-yes");
#endif
#if !__has_include("aux/definitely_missing_w5.h")
  puts("quote-no");
#endif
  return 0;
}
