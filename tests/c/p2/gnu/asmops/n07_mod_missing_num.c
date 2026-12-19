// MODE: compile-fail
// FEATURES: lang.gnu.asm-extended
// ORACLE: none
// DIAG: operand number missing after %-letter
// gcc 13: a %-letter with no operand number after it is rejected
// with: operand number missing after %-letter
int main(void) {
  int x = 0, y = 1;
  __asm__ ("movl %" "a, %0" : "=r"(x) : "r"(y));
  return 0;
}
