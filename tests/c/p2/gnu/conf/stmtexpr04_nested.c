// FEATURES: lang.gnu.stmt-expr
// MODE: run
#include <stdio.h>

static int pick(int i) {
  return ({
    int r = ({
      int t = i * 2;
      t;
    });
    r + 1;
  });
}

int main(void) {
  printf("%d\n", pick(5));
  printf("%d\n", ({ int x = 3; ({ x + 1; }) + ({ x * 2; }); }));
  char c = ({ 'A' + 1; });
  printf("%c\n", c);
  double d = ({ 1 / 2.0 + ({ 0.25; }); });
  printf("%d\n", d == 0.75);
  return 0;
}
