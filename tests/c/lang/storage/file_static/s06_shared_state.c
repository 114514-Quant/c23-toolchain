// FEATURES: lang.decl.storage-static lang.expr.arith
// State in a file-scope object shared by two functions.
#include <stdio.h>
static int state = 1;
void bump(void) { state = state * 3 + 1; }
int read(void) { return state; }
int main(void) {
  printf("%d\n", read());
  bump(); printf("%d\n", read());
  bump(); printf("%d\n", read());
  bump(); printf("%d\n", read());
  return 0;
}
