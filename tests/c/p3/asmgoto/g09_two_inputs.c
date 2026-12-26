// FEATURES: lang.gnu.asm-extended
// ORACLE: gcc
// asm goto with two inputs and a read-modify-write output: the read-write output also
// occupies the input number of its implicit initial value, so the first label is %l4.
int main(void) {
  long a = 3, b = 5, s = 0;
  __asm__ goto ("leaq (%1, %2), %0\n\tjmp %l4"
                : "+r"(s) : "r"(a), "r"(b) : : done);
  return 1;
done:
  return s == 8 ? 0 : 2;
}
