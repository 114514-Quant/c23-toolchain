/* L3-DBG2-CG: file-scope statics and block-scope static locals. */
#include <stdio.h>
static int fileScoped = 5;
int bump(void) { static int n = 100; n++; return n; }
int main(void) {
  bump();
  bump();
  printf("%d %d\n", bump(), fileScoped);
  return 0;
}
/* EXPECT: 103 5 */
