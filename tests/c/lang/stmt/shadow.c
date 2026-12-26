// FEATURES: lang.stmt.compound-scope
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 1;
  {
    int x = 2;
    {
      int x = 3;
      printf("%d", x);
    }
    printf("%d", x);
    x = 20;
  }
  printf("%d\n", x);
  /* shadowing in a loop body: the outer variable is untouched */
  int y = 100;
  for (int i = 0; i < 3; i++) {
    int y = i;
    printf("%d", y);
  }
  printf(" %d\n", y);
  return 0;
}
