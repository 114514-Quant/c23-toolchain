/* L3-DBG3-TYPEDEF2 (shadowing + negative): a block-scope typedef shadows a
   file-scope typedef of the SAME NAME — the two DIEs must stay distinct
   (keyed by table index) and each object must point at the one its
   declaration spelled.  `c` and `p` are declared BEFORE the block so both
   `T` typedefs are live at once and every probed variable is initialized
   before the gdb breakpoint (the last printf line — `break main` would
   stop before the assignments and compare uninitialized stack bytes).
   A pointer declarator (`U *p`) is NOT a named use: the pointer's pointee
   keeps the underlying type's record (gcc points the pointer at the
   typedef DIE too; we keep the structural pointee — the documented choice
   for this task, visible only in readelf output).  The gdb comparison
   therefore covers `ptype p` (identical) but NOT `print p`, whose rendered
   pointee cast `(U *)` vs `(unsigned int *)` differs by design. */
#include <stdio.h>
typedef char T;        /* file-scope T: char */
typedef unsigned U;
T g;

int main(void) {
  T c = 'x';           /* file-scope T: char */
  U *p = 0;
  {
    typedef int T;     /* block-scope T: int, shadows the file-scope one */
    T b = 5;
    g = (T)(char)b;
    printf("%d %d\n", (int)b, (int)g);
    printf("%d %d\n", (int)c, (int)(p == 0));
  }
  return 0;
}
/* EXPECT: 5 5 120 1 */
