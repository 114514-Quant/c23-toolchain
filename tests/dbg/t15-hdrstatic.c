/* L3-DBG2-CG: block-scope static local defined in a HEADER.  `hcount` comes from
   t15-hdrstatic.h (its `static int hits` sits on header line 6); `mid` is defined
   in this file right after the include, so its line numbers overlap the header
   function's range.  The `hits` DIE must nest under `hcount`, never under `mid`. */
#include "t15-hdrstatic.h"

int mid(void) { return 7; }
#include <stdio.h>
int main(void) { hcount(); hcount(); printf("%d %d\n", hcount(), mid()); return 0; }
/* EXPECT: 3 7 */
