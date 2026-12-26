// FEATURES: lang.gnu.asm-extended
// ORACLE: gcc
// asm goto: the fallthrough path of a read-modify-write output.
int main(void) {
  int r = 7;
  __asm__ goto ("movl $3, %0" : "+r"(r) : : : done);
  return r == 3 ? 0 : 1;
done:
  return 2;
}
