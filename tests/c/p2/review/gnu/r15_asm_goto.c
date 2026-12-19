// r15: asm goto.  GCC compiles and runs this; the toolchain does not support asm goto and
// must reject it with a diagnostic that names the construct (not silently, and not by
// ignoring the goto form).
// FEATURES: lang.gnu.asm-extended
// DIAG: asm goto|not supported
int f(int x) {
  __asm__ goto ("jmp %l[done]" : : : "memory" : done);
  return 1;
done:
  return 0;
}

int main(void) {
  return f(1);
}
