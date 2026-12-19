// FEATURES: lang.init.string-array
// ORACLE: any
#include <stdio.h>
char tab[2][6] = {"abc", "de"};
int main(void) {
  printf("%d %d %d %d\n", tab[0][0], tab[0][3], tab[1][0], tab[1][2]);
  return 0;
}
