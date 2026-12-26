// FEATURES: lang.stmt.labels-c23
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  int x = 2;
  switch (x) {
    case 1: x += 10; break;
    case 2: x += 20; break;
  end:
  }
  printf("%d\n", x);
  return 0;
}
