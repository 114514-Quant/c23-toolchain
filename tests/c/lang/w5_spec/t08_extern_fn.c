// FEATURES: lang.decl.storage-extern
// extern on a function declaration: extern is optional and has no effect
#include <stdio.h>
extern int triple(int v);
int triple(int v) { return 3 * v; }
int main(void) {
  printf("%d\n", triple(21));
  return 0;
}
