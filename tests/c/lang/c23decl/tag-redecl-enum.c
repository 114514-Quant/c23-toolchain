// FEATURES: lang.decl.tag-redecl-c23
// MODE: run
// ORACLE: gcc
#include <stdio.h>
enum E { A = 1, B = 2 };
enum E { A = 1, B = 2 }; /* compatible redefinition */
int main(void) {
  enum E e = B;
  printf("%d %d\n", A, e);
  return 0;
}
