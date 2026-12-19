// FEATURES: lang.init.string-array lang.init.static-address lang.expr.string-literal-obj
// ORACLE: any
#include <stdio.h>
const char *p = "hello";
const char *tab[] = {"one", "two", "three"};
int main(void) {
  printf("%s %s %s\n", p, tab[1], tab[2]);
  printf("%c %c\n", tab[1][0], tab[2][1]);
  const char *q = tab[2] + 2;
  printf("%s\n", q);
  printf("%d\n", tab[0][0] == 'o');
  return 0;
}
