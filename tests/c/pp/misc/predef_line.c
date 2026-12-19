// FEATURES: pp.predef-file-line
// ORACLE: any
#include <stdio.h>
/* __LINE__ expands at the point of use, not of definition */
#define AT __LINE__
int main(void) {
  int a = __LINE__;
  int b = AT;
  int c = AT;
  printf("%d %d %d\n", a, b, c);
  return 0;
}
