// FEATURES: lang.decl.array-declarator lang.diag.pedantic
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// Zero-length arrays are a GNU extension accepted in strict -std modes without
// -pedantic-errors, including as struct members and block-scope declarations;
// GCC/clang print "4 0 0".
#include <stdio.h>
struct S { int a[0]; int b; };
int main(void) {
  int z[0];
  printf("%zu %zu %zu\n", sizeof(struct S), sizeof(z), (size_t)0);
  return 0;
}
