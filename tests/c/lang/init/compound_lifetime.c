// FEATURES: lang.init.compound-literal
#include <stdio.h>
int main(void) {
  int sum = 0;
  for (int i = 1; i <= 3; i++) {
    int *p = (int[]){i, i * i};
    sum += p[0] + p[1];
    printf("%d %d\n", p[0], p[1]);
  }
  printf("sum=%d\n", sum);
  return 0;
}
