// FEATURES: pp.has-c-attribute
#include <stdio.h>
int main(void) {
#if __has_c_attribute(nodiscard) > 0
  printf("attr-yes\n");
#endif
#if __has_c_attribute(no_such_attribute_xyz) == 0
  printf("attr-no\n");
#endif
  return 0;
}
