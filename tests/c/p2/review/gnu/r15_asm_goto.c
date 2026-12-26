// r15: asm goto.  GCC compiles and runs this; the toolchain supports the goto form with
// label operands and dispatches to the named C label.
// FEATURES: lang.gnu.asm-extended
int f(int x) {
  __asm__ goto ("jmp %l[done]" : : : "memory" : done);
  return 1;
done:
  return 0;
}

int main(void) {
  return f(1);
}
