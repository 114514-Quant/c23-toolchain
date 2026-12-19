/* g23: statement expressions containing switches and nested loops */
// FEATURES: lang.gnu.stmt-expr lang.stmt.switch lang.stmt.for
#include <stdio.h>
int main(void) {
  int r = ({ int x = 2, v = 0;
             switch (x) { case 1: v = 10; break; case 2: v = 20; break; default: v = 30; }
             v; });
  int t = ({ int s = 0, i, j;
             for (i = 0; i < 3; i++)
               for (j = 0; j < 4; j++)
                 s += i + j;
             s; });
  printf("%d %d\n", r, t);
  return 0;
}
