/* L3-DBG3-LINE: main file including a header that defines a function.  The
   line table must carry rows for BOTH files: hcount's body rows name
   t02-hdr.h, main's rows name t02-header.c, and each DW_AT_decl_file points
   at the file the subprogram was defined in. */
#include "t02-hdr.h"
#include <stdio.h>
int main(void) { hcount(); printf("%d\n", hcount()); return 0; }
/* EXPECT: 2 */
