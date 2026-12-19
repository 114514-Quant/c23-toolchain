// FEATURES: lang.stmt.return lang.stmt.while
// MODE: run
#include <stdio.h>
int find(int limit) {
  int i = 0;
  while (1) {
    i++;
    if (i * i > 20)
      return i;
  }
}
int main(void) {
  printf("r=%d\n", find(20));
  return 0;
}
