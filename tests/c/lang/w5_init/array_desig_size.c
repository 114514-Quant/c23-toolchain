// FEATURES: lang.init.unknown-size lang.init.designated
// ORACLE: any
#include <stdio.h>
int a[] = {[4] = 9};
int main(void) {
  printf("%d %d\n", (int)(sizeof a / sizeof a[0]), a[4]);
  return 0;
}
