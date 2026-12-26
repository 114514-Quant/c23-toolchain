// FEATURES: pp.has-include
#include <stdio.h>
int main(void) {
#if __has_include(<stdio.h>)
  printf("angle-yes\n");
#endif
#if !__has_include(<no_such_header_xyz.h>)
  printf("angle-no\n");
#endif
  return 0;
}
