// FEATURES: pp.predef-file-line
// ORACLE: any
// C23 6.10.10.1: __LINE__ expands at the point of use, not of definition.
#include <stdio.h>
#define AT __LINE__
int main(void) {
  int a = AT;
  int b = AT;
  printf("%d\n", b == a + 1);
  return 0;
}
