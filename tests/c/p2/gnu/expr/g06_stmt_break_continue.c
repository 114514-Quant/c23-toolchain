// g06: break and continue inside a statement expression act on the enclosing loop
// FEATURES: lang.gnu.stmt-expr lang.stmt.break-continue lang.stmt.for
#include <stdio.h>
int main(void) {
  int total = 0;
  for (int i = 0; i < 10; i++) {
    int r = ({ if (i == 3) continue; if (i == 8) break; i * 2; });
    total += r;
  }
  /* i = 0,1,2,4,5,6,7 contribute 0+2+4+8+10+12+14 = 50 */
  printf("%d\n", total);
  int seen = 0;
  while (1) {
    int v = ({ seen++; if (seen < 4) continue; seen; });
    if (v >= 4) break;
  }
  printf("%d\n", seen);
  return 0;
}
