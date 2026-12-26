// FEATURES: lang.gnu.stmt-expr
// MODE: run
#include <stdio.h>

int main(void) {
  int sum = ({
    int s = 0;
    for (int i = 1; i <= 10; i++)
      s += i;
    s;
  });
  printf("%d\n", sum);
  int cls = ({
    int x = 7, r;
    if (x > 5) r = 1;
    else r = 0;
    r;
  });
  printf("%d\n", cls);
  int n = ({
    int i = 0, v = 40;
    while (v < 50) { v++; i++; }
    i;
  });
  printf("%d\n", n);
  return 0;
}
