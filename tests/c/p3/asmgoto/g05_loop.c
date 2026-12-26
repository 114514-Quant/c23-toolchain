// FEATURES: lang.gnu.asm-extended
// ORACLE: gcc
// asm goto: a countdown loop inside the template, then a jump out to a C label.
// a read-write output also occupies the input number of its implicit initial value,
// so the first label is %l2.
int main(void) {
  int n = 5;
  __asm__ goto (
    ".Lcnt:\n\t"
    "decl %0\n\t"
    "jz %l2\n\t"
    "jmp .Lcnt"
    : "+r"(n) : : : done);
  return 1;
done:
  return n == 0 ? 0 : 2;
}
