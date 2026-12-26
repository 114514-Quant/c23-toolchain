// FEATURES: lang.decl.storage-extern
// Several extern declarations of one object; exactly one definition.
#include <stdio.h>
extern int x;
extern int x;
int x = 3;
extern int x;
int main(void) {
  extern int x;
  printf("%d\n", x);
  x = 8;
  printf("%d\n", x);
  return 0;
}
