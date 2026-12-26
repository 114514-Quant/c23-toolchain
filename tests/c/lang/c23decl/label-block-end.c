// FEATURES: lang.stmt.labels-c23
// MODE: run
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 0;
  for (int i = 1; i <= 4; i++) {
    x += i;
    if (x > 5) goto done;
  }
done:
  printf("%d\n", x);
  return 0;
}
