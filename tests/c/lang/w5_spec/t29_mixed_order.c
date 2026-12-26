// MODE: run
// FEATURES: lang.type.qualifiers lang.decl.storage-static
// C23 6.7p2: declaration specifiers may appear in any order
#include <stdio.h>
int main(void) {
  static const int k = 4;
  const static int m = 6;
  unsigned int static const n = 2;
  printf("%d\n", k + m + n);
  return 0;
}
