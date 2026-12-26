/* L3-DBG3-DIE (O1): internal-linkage (static) subprograms must NOT carry
   DW_AT_external; external-linkage ones must. */
#include <stdio.h>
static int helper(int x) { return x * 2; }
int main(void) {
  printf("%d\n", helper(21));
  return 0;
}
/* EXPECT: 42 */
