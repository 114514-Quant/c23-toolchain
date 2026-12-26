/* L3-DBG3-LINE: inlined code attribution.  At -O0 hsq's rows name the header;
   at -O2 the call is inlined into main and the inlined addresses must still
   carry the header's file/line in the line table. */
#include "t04-inline.h"
#include <stdio.h>
int main(void) { printf("%d\n", sq(6)); return 0; }
/* EXPECT: 36 */
