// FEATURES: lang.init.scalar
// ORACLE: any
#include <stdio.h>
int add(int x, int y) { return x + y; }
int main(void) {
  int a = add(2, 3);
  int b = a * 2;
  char c = 'Q';
  int local = 4;
  int *p = &local;
  printf("%d %d %c %d\n", a, b, c, *p);
  return 0;
}
