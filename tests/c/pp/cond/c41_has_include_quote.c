// FEATURES: pp.has-include
#include <stdio.h>
int main(void) {
#if __has_include("aux/hi_a.h")
  printf("quote-yes\n");
#endif
#if !__has_include("aux/definitely_missing_xyz.h")
  printf("quote-no\n");
#endif
  return 0;
}
