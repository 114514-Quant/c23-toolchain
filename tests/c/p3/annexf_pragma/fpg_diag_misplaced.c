/* fpg_diag_misplaced
   A FENV_ROUND pragma after a statement in a compound statement is
   rejected: it must appear at the start of the block (C23 7.6.2). */
// FEATURES: pp.pragma
// ORACLE: any
// MODE: compile-fail
// DIAG: error: .*must appear at the start
int main(void) {
  int x = 0;
  {
    x = 1;
#pragma STDC FENV_ROUND FE_UPWARD
    (void)x;
  }
  return x - 1;
}
