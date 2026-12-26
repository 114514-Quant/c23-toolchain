/* plain extern: the other TU renamed its definition to this symbol */
extern int al02_renamed;
int al02_bump(void) { al02_renamed += 1; return al02_renamed; }
