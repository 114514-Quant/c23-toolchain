// FEATURES: lang.decl.storage-extern
// An extern declaration followed later by the definition in the same TU.
#include <stdio.h>
extern int later;
int use(void) { return later; }
int later = 41;
int main(void) {
  printf("%d\n", later);
  printf("%d\n", use());
  later += 1;
  printf("%d\n", use());
  return 0;
}
