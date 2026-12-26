// FEATURES: lang.stmt.compound-scope lang.stmt.null
// MODE: run
#include <stdio.h>
int main(void) {
  int a = 0;
  { } /* empty block */
  { { { } } }
  ; /* null statement */
  ;; /* two null statements */
  if (a == 0)
    ; /* empty then-branch */
  else
    a = 1;
  while (0)
    ; /* null loop body */
  printf("a=%d\n", a);
  return 0;
}
