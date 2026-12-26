// MODE: run
// FEATURES: lang.decl.auto
// C23 6.7.1p5: auto infers the type from the initializer
#include <stdio.h>
int main(void) {
  auto i = 7;
  auto d = i * 2;
  printf("%d\n", i);
  printf("%d\n", d);
  printf("%zu\n", sizeof(i));
  return 0;
}
