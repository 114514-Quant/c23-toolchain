// FEATURES: lang.stmt.if lang.stmt.compound-scope
// MODE: run
#include <stdio.h>
int main(void) {
  int count = 0;
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      if (i == j)
        count++;
      else if (i < j)
        count += 2;
      else
        count += 3;
    }
  }
  printf("count=%d\n", count);
  if (count > 0)
    if (count > 20)
      if (count > 100)
        printf("huge\n");
      else
        printf("mid\n");
    else
      printf("small\n");
  return 0;
}
