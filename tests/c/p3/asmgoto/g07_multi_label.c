// FEATURES: lang.gnu.asm-extended
// ORACLE: gcc
// asm goto: dispatch on the input value to one of two C labels.
int main(void) {
  int x = 2;
  __asm__ goto (
    "cmpl $1, %0\n\t"
    "je %l1\n\t"
    "cmpl $2, %0\n\t"
    "je %l2"
    : : "r"(x) : : one, two);
  return 3;
one:
  return 1;
two:
  return 0;
}
