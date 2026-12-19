// FEATURES: lang.stmt.for-decl lang.stmt.compound-scope
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 100;
  for (int i = 0; i < 3; i++)
    printf("in=%d ", i);
  printf("outer=%d\n", i);
  for (int i = 5; i > 3; i--)
    printf("down=%d ", i);
  printf("outer=%d\n", i);
  return 0;
}
