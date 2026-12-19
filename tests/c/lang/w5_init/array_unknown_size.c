// FEATURES: lang.init.unknown-size
// ORACLE: any
#include <stdio.h>
int a[] = {1, 2, 3, 4};
char s[] = "hi";
int main(void) {
  printf("%d %d %d\n", (int)(sizeof a / sizeof a[0]), (int)sizeof s, s[1]);
  return 0;
}
