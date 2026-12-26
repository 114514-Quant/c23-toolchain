// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
// DIAG: 'asm' operand has impossible constraints
// gcc 13: a "+t" output already occupies st(0), so a separate "t"
// input cannot claim the same slot ("'asm' operand has impossible
// constraints"); the input must use a matching-digit constraint.
int main(void) {
  double d = 1.0, e = 2.0;
  __asm__ ("" : "+t"(d) : "t"(e));
  return 0;
}
