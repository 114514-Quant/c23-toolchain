// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
/* violates 6.5.15p6 (C23 6.5.15): one ?: operand is void, the other is not */
int main(void) {
  int c = 1;
  return c ? (void)0 : 1;
}
