// FEATURES: pp.stringize pp.rescan
// MODE: run
#include <stdio.h>
#include <string.h>
#define str(s) # s
#define xstr(s) str(s)
#define FOO bar
int main(void) {
  printf("%d %d\n", strcmp(str(FOO), "FOO") == 0,
         strcmp(xstr(FOO), "bar") == 0);
  printf("%d\n", strcmp(str(a  +   b), "a + b") == 0);
  printf("%d\n", strcmp(str(), "") == 0);
  return 0;
}
