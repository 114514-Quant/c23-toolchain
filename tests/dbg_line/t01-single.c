/* L3-DBG3-LINE: single-file program.  With only one source file the .file
   table must hold exactly that file (entry 1), every .loc row must use file
   number 1, and every subprogram's DW_AT_decl_file must be 1. */
static int twice(int x) { return x + x; }
#include <stdio.h>
int main(void) { printf("%d\n", twice(21)); return 0; }
/* EXPECT: 42 */
