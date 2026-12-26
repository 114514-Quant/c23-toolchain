/* L3-DBG3-LINE: header with a function; its body lines must be attributed to
   the header file in the line table and in DW_AT_decl_file. */
static int hcount(void) { static int hits = 0; hits++; return hits; }
