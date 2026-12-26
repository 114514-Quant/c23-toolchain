// FEATURES: lang.decl.typedef
// MODE: run
// ORACLE: any
// C23 6.2.1p7: a block-scope typedef hides the file-scope name of the same identifier
#include <stdio.h>
typedef int T;
int main(void) {
  printf("%zu\n", sizeof(T));
  {
    typedef double T;
    T x = 1.5;
    printf("%zu\n", sizeof(T));
    printf("%d\n", (int)(x * 2));
  }
  printf("%zu\n", sizeof(T));
  return 0;
}
