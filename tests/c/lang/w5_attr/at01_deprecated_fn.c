// FEATURES: lang.decl.attr-std
// MODE: run
// C23 6.7.13: [[deprecated]] marks an entity as deprecated; the program is valid
// and the entity still works.
// ORACLE: any
#include <stdio.h>
[[deprecated]] int old_add(int a, int b) { return a + b; }
[[deprecated("use new_mul")]] int old_mul(int a, int b) { return a * b; }
int main(void) {
  printf("%d %d\n", old_add(2, 3), old_mul(4, 5));
  return 0;
}
