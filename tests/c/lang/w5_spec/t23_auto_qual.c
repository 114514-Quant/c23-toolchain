// MODE: run
// FEATURES: lang.decl.auto
// C23 6.7.1: auto combines with qualifiers; auto p = &v is int *
#include <stdio.h>
int main(void) {
  int base = 3;
  const auto c = base;
  auto p = &base;
  *p = 9;
  printf("%d\n", base);
  printf("%d\n", c);
  printf("%d\n", (int)sizeof(*p));
  return 0;
}
