// FEATURES: lang.init.unknown-size lang.init.array
// ORACLE: any
#include <stdio.h>
int a[] = {1, 2, 3, 4, 5};
char s[] = "hello";
int m[][2] = {{1, 2}, {3, 4}, {5, 6}};
double d[] = {1.5, 2.5};
int main(void) {
  printf("%zu %zu\n", sizeof a / sizeof a[0], sizeof s);
  printf("%d %d\n", a[0], a[4]);
  printf("%s\n", s);
  printf("%zu\n", sizeof m / sizeof m[0]);
  printf("%d %d\n", m[0][0], m[1][1]);
  printf("%d %d\n", (int)(d[0] * 2), (int)(d[1] * 2));
  return 0;
}
