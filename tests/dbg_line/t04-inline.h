/* L3-DBG3-LINE: header with an inlineable static; at -O2 its body is inlined
   into main and the line table must attribute the inlined addresses to the
   header file (no DW_TAG_inlined_subroutine required). */
static int sq(int x) { return x * x; }
