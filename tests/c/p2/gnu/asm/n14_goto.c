// MODE: compile-fail
// FEATURES: lang.gnu.asm-extended
// ORACLE: none
// gcc 13 accepts asm goto; this toolchain does not support it yet.
int main(void) {
  __asm__ goto ("jmp %l0" :::: lab);
lab:
  return 0;
}
