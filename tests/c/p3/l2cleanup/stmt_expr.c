// FEATURES: lang.gnu.stmt-expr
// MODE: run
// ORACLE: gcc
// A statement-expression's locals are cleaned when the expression ends,
// before the result is used further.
#include <stdio.h>
int log_[8], n;
void note(int *p) { log_[n++] = *p; }
int main(void) {
  int r = ({ int t __attribute__((cleanup(note))) = 4; t * 2; });
  printf("%d %d\n", r, log_[0]);
  return 0;
}
