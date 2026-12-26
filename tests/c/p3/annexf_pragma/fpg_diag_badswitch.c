/* fpg_diag_badswitch
   FP_CONTRACT takes only ON, OFF or DEFAULT (C23 6.10.6p2). */
// FEATURES: pp.pragma
// ORACLE: any
// MODE: compile-fail
// DIAG: error: invalid argument
#pragma STDC FP_CONTRACT MAYBE
int main(void) { return 0; }
