// FEATURES: lang.decl.storage-extern
// extern declaration followed by the definition in the same translation unit
#include <stdio.h>
extern int shared;
int shared = 42;
int main(void) {
  printf("%d\n", shared);
  return 0;
}
