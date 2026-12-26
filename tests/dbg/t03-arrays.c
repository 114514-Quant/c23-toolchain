/* L3-DBG2-CG: one- and two-dimensional array locals. */
#include <stdio.h>
int main(void) {
  int a[4] = {10, 20, 30, 40};
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  char msg[6] = "abcde";
  int sum = 0;
  for (int i = 0; i < 4; i++) sum += a[i];
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++) sum += m[i][j];
  printf("%d %s %c\n", sum, msg, msg[4]);
  return 0;
}
/* EXPECT: 121 abcde e */
