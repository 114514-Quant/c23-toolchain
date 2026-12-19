// FEATURES: pp.predef-std
// ORACLE: any
// C23 6.10.10.1: __STDC_VERSION__ is an integer constant denoting the standard
// version; a C23 implementation has a value greater than 201710L.
#include <stdio.h>
int main(void) {
#if __STDC_VERSION__ > 201710L
  long delta = (long)__STDC_VERSION__ - 201710L;
  printf("%d\n", delta > 0);
#else
  puts("too old");
  return 1;
#endif
  return 0;
}
