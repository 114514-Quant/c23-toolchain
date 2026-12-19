// FEATURES: lang.init.designated
#include <stdio.h>
int main(void) {
  char s[10] = {[1] = 'x', [3] = 'y'};
  printf("%d %d %d %d %d\n", s[0], s[1], s[2], s[3], s[9]);
  char t[6] = {'a', [4] = 'b'};
  printf("%d %d %d\n", t[0], t[4], t[5]);
  return 0;
}
