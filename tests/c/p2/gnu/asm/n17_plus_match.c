// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
// A "+" output may not additionally be listed as a matching-constraint input
// (gcc 13: "inconsistent operand constraints in an 'asm'").
int main(void) {
  int x = 1;
  __asm__ ("" : "+r"(x) : "0"(x));
  return 0;
}
