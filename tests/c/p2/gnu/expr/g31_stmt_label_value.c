// g31: label defined inside a statement expression as a goto target; the label sits on the
// last expression statement, which is the value of the statement expression
// FEATURES: lang.gnu.stmt-expr lang.stmt.goto
#include <stdio.h>
int main(void) {
  int lbl = ({ int r = 1; goto out; r = 2; out: r; });
  printf("%d\n", lbl);
  return lbl - 1;
}
