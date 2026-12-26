// MODE: run
// FEATURES: lang.gnu.asm-extended
// ORACLE: gcc
// asm goto: an unconditional jump out of the asm to a C label.
int main(void) {
  __asm__ goto ("jmp %l0" :::: lab);
  return 1;
lab:
  return 0;
}
