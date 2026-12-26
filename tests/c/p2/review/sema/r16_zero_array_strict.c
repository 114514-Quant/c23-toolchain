// FEATURES: lang.decl.array-declarator lang.diag.pedantic
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// Zero-length arrays are a GNU extension: GCC/clang accept them outside -pedantic
// (a pedwarn appears only under -pedantic), so a strict -std mode without
// -pedantic-errors must not reject them; sizeof(x) is 0.
#include <stdio.h>
int x[0];
int main(void) {
  printf("%zu\n", sizeof(x));
  return 0;
}
