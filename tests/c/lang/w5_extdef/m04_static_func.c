// FEATURES: lang.decl.storage-static lang.func.definition
// FILES: aux/m04_other.c
// A static helper in another TU, reached through its exported wrapper.
#include <stdio.h>
extern int call(void);
int main(void) {
  printf("%d\n", call());
  return 0;
}
