// FEATURES: lang.decl.storage-static
// ORACLE: gcc
// register inside a block is valid and behaves like an automatic object.
#include <stdio.h>
int main(void) {
  register int i, s = 0;
  for (i = 0; i < 5; i++) s += i;
  printf("%d\n", s);
  return 0;
}
