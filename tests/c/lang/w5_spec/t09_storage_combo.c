// FEATURES: lang.decl.storage-static lang.type.qualifiers
// storage-class specifier and qualifiers may combine in any order
#include <stdio.h>
static const unsigned long limit = 1000000UL;
int main(void) {
  unsigned long v = limit / 1000UL;
  printf("%lu\n", v);
  printf("%zu\n", sizeof limit);
  return 0;
}
