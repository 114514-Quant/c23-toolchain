// FEATURES: lang.gnu.asm-extended
// asm goto: a memory output is written in place on the taken path.
int main(void) {
  int v = 0;
  __asm__ volatile goto ("movl $9, %0\n\tjmp %l1" : "=m"(v) : : : done);
  return 1;
done:
  return v == 9 ? 0 : 2;
}
