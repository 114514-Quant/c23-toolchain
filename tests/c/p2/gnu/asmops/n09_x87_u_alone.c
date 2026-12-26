// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
// ORACLE: none
// DIAG: output registers must be grouped at top of stack
// gcc 13 ("x86 Floating-Point asm Operands"): a u output occupies
// st(1), so it needs a t output before it; a lone "=u" is rejected.
int main(void) {
  double d = 0.0;
  __asm__ ("" : "=u"(d));
  return 0;
}
