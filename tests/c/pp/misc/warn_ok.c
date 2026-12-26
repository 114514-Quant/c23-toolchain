// FEATURES: pp.warning
// ORACLE: any
#include <stdio.h>
int main(void) {
#warning this is a warning, not an error
  puts("warning ok");
  return 0;
}
