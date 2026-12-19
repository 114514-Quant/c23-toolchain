// g07: goto out of a statement expression; labels inside statement expressions
// FEATURES: lang.gnu.stmt-expr lang.stmt.goto
#include <stdio.h>
int main(void) {
  int v = ({ int t = 1; if (t) goto out; 0; });
  printf("no %d\n", v);
  return 1;
out:
  printf("out\n");
  int w = ({ int i = 0; again: i++; if (i < 3) goto again; i; });
  printf("%d\n", w);
  return 0;
}
