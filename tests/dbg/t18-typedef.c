/* L3-DBG3-DIE (O2, regression only): typedefs (including typedef-of-typedef)
   compile and run correctly.  The DWARF DW_TAG_typedef DIEs are NOT emitted
   yet: the Sema->TUnit boundary drops typedef names (Sema/Decl.lean
   declareOrd; TUnit has no typedef records), tracked as an ownership blocker
   in the task report — so this file checks behavior only, no DIE shapes. */
#include <stdio.h>
typedef unsigned long my_size;
typedef my_size my_off;
typedef struct Pt { int x; int y; } Pt;
int main(void) {
  my_size s = 5;
  my_off o = 7;
  Pt p = { 2, 3 };
  printf("%lu %lu %d %d\n", s, o, p.x, p.y);
  return 0;
}
/* EXPECT: 5 7 2 3 */
