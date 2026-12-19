// FEATURES: lang.stmt.return
// MODE: run
#include <stdio.h>
static int abs2(int x) {
  if (x < 0)
    return -x;
  return x;
}
static void show(int x) {
  if (x == 0) {
    printf("zero\n");
    return;
  }
  printf("nonzero %d\n", x);
}
static int early(int n) {
  int i = 0;
  while (1) {
    if (i == n)
      return i;
    i++;
  }
}
int main(void) {
  printf("%d %d %d\n", abs2(-7), abs2(7), abs2(0));
  show(0);
  show(3);
  printf("%d\n", early(4));
  return 0;
}
