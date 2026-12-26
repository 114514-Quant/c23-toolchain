// FEATURES: lang.gnu.asm-extended
// ORACLE: gcc
// asm goto: a register output written before the jump is still stored back on the taken
// path (the dispatch arms converge before the write-back).
int main(void) {
  int r = 0;
  __asm__ goto ("movl $5, %0\n\tjmp %l1" : "=r"(r) : : : done);
  return 1;
done:
  return r == 5 ? 0 : 2;
}
