// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
// ORACLE: none
// gcc 13 rejects an integer operand under the x87 constraints t/u.
int main(void) {
  int x = 0;
  __asm__ ("" : "=t"(x));
  return 0;
}
