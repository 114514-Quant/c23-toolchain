// FEATURES: lang.gnu.stmt-expr
// MODE: run
#include <stdio.h>

int main(void) {
  int a = ({ 1 + 2; });
  int b = ({ int t = 10; t * 4; });
  long l = ({ 100L; });
  printf("%d %d %ld\n", a, b, l);
  printf("%d\n", ({ 0; }));
  printf("%d\n", ({ ; 5; }));
  return 0;
}
