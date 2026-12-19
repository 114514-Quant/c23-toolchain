// FEATURES: lang.gnu.alignof-expr lang.decl.alignof
// MODE: run
#include <stdio.h>

int main(void) {
  printf("%zu\n", __alignof__(char));
  printf("%zu\n", __alignof__(short));
  printf("%zu\n", __alignof__(int));
  printf("%zu\n", __alignof__(long));
  printf("%zu\n", __alignof__(long long));
  printf("%zu\n", __alignof__(double));
  printf("%zu\n", __alignof__(void *));
  return 0;
}
