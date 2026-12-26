// FEATURES: lang.gnu.asm-extended
// asm goto whose template never jumps: the fallthrough path runs and the label section
// is still accepted.
int main(void) {
  int x = 0;
  __asm__ goto ("nop" : : "r"(x) : : lab);
  x = 1;
lab:
  return x == 1 ? 0 : 2;
}
