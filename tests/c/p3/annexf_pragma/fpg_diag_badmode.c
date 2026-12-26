/* fpg_diag_badmode
   An unknown rounding direction in FENV_ROUND is rejected (C23 7.6.2). */
// FEATURES: pp.pragma
// ORACLE: any
// MODE: compile-fail
// DIAG: error: invalid rounding direction
#pragma STDC FENV_ROUND FE_SIDEWAYS
int main(void) { return 0; }
