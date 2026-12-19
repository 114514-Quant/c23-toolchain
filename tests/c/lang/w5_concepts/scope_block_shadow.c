// FEATURES: lang.stmt.compound-scope
// MODE: run
// 6.2.1p4 - an inner block may shadow an outer identifier; the outer
// object keeps its own value and lifetime
#include <stdio.h>
int x = 10;
int main(void) {
  {
    int x = 20;
    {
      int x = 30;
      printf("%d\n", x);
    }
    printf("%d\n", x);
  }
  printf("%d\n", x);
  return 0;
}
