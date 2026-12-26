// FEATURES: lang.decl.unnamed-params
// ORACLE: any
#include <stdio.h>
/* C23: unnamed parameters in a definition */
static int pick(int a, int) { return a; }
static int second(int, int b) { return b; }
int main(void) {
  printf("%d %d\n", pick(7, 9), second(7, 9));
  return 0;
}
