/* L3-DBG3-LINE: `#line` directives.  `#line 100 "gen.c"` renumbers the next
   line to 100 and renames the file to gen.c; a later plain `#line 5` keeps
   the renamed file.  Rows and DW_AT_decl_file must use the renamed file and
   renumbered lines, while the CU name stays the real main file (gcc parity). */
#line 100 "gen.c"
static int mk(void) { return 7; }
#line 5
static int five(void) { return 5; }
#include <stdio.h>
int main(void) { printf("%d %d\n", mk(), five()); return 0; }
/* EXPECT: 7 5 */
