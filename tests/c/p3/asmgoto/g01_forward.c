// FEATURES: lang.gnu.asm-extended
// ORACLE: gcc
// asm goto: an unconditional jump to a C label skips the fallthrough return.
int main(void) {
  __asm__ goto ("jmp %l0" :::: done);
  return 1;
done:
  return 0;
}
