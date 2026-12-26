/* fpg_diag_badname
   An unknown pragma name after STDC is rejected (C23 6.10.6p2). */
// FEATURES: pp.pragma
// ORACLE: any
// MODE: compile-fail
// DIAG: error: invalid pragma name
#pragma STDC FROB ON
int main(void) { return 0; }
