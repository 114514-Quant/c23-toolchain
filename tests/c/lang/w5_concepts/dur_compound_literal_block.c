// FEATURES: lang.init.compound-literal-storage
// MODE: run
// 6.5.2.5p5 - a block-scope compound literal has the automatic storage
// duration of the enclosing block
#include <stdio.h>
int main(void) {
  int *p = &(int){5};
  int sum = 0;
  for (int i = 1; i <= 3; i++) {
    sum += i;
  }
  *p = *p + sum;
  printf("%d\n", *p);
  return *p == 11 ? 0 : 1;
}
