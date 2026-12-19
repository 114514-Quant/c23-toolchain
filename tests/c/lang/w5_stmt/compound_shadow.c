// FEATURES: lang.stmt.compound-scope
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 1;
  {
    int x = 2;
    {
      int x = 3;
      printf("inner=%d\n", x);
    }
    printf("mid=%d\n", x);
  }
  printf("outer=%d\n", x);
  {
    int x = 4; /* a fresh block-scope x after the earlier blocks ended */
    printf("later=%d\n", x);
  }
  return 0;
}
