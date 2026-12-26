// FEATURES: lang.gnu.asm-extended
// ORACLE: gcc
// an asm goto inside a loop: the taken target is inside the loop body, so the loop must
// stay intact under optimization.
int f(int n) {
  int s = 0;
  for (int i = 0; i < n; i++) {
    __asm__ goto ("jmp %l0" : : : : skip);
    s += 1;
skip:
    ;
  }
  return s;
}
int main(void) { return f(4) == 0 ? 0 : 1; }
