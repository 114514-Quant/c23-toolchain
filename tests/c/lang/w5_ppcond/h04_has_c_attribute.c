// FEATURES: pp.has-c-attribute
// MODE: run
// C23 6.10.1: __has_c_attribute is nonzero for known, 0 for unknown attributes
#include <stdio.h>
int main(void) {
#if __has_c_attribute(nodiscard) > 0
  puts("nodiscard");
#endif
#if __has_c_attribute(deprecated) > 0
  puts("deprecated");
#endif
#if __has_c_attribute(no_such_attribute_w5) == 0
  puts("unknown");
#endif
  return 0;
}
