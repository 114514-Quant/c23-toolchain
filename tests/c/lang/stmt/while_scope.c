// FEATURES: lang.stmt.while lang.stmt.compound-scope
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0;
  while (i < 3) {
    int twice = i * 2;      /* fresh each iteration */
    int shadow = i;
    {
      int shadow = i * 10;  /* inner block shadows outer */
      printf("%d:%d:%d ", i, twice, shadow);
    }
    printf("%d ", shadow);
    i++;
  }
  printf("\n");
  return 0;
}
