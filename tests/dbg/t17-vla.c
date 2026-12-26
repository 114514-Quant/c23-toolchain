/* L3-DBG3-DIE (F2): VLA locals.  The variable DIE's DW_AT_location is a frame
   slot holding the array's address (one DW_OP_deref past the load), and the
   array's subrange carries DW_AT_count as a DWARF expression loading an
   artificial length variable spilled at the declaration (gcc's scheme). */
#include <stdio.h>
int main(void) {
  int n = 4;
  int a[n];
  int m = 3;
  int b[m][2];
  for (int i = 0; i < n; i++) a[i] = i * i;
  for (int i = 0; i < m; i++)
    for (int j = 0; j < 2; j++) b[i][j] = i * 10 + j;
  printf("%d %d %d %d\n", (int)(sizeof a / sizeof a[0]), a[3],
         b[2][1], (int)(sizeof b / sizeof b[0]));
  return 0;
}
/* EXPECT: 4 9 21 3 */
