// MODE: compile-fail
// FEATURES: lang.gnu.asm-extended
// DIAG: invalid constraints for operand
// gcc 13: %a needs an operand that names an address or a constant
// ("p", "r", "i"); a memory operand like "m" is rejected
// ("invalid constraints for operand").
int main(void) {
  int x = 0, y = 1;
  __asm__ volatile ("movl %" "a1, %0" : "=r"(x) : "m"(y));
  return 0;
}
