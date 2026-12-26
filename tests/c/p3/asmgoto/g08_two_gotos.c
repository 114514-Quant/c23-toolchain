// FEATURES: lang.gnu.asm-extended
// ORACLE: gcc
// two asm goto statements in one function; their internal dispatch labels must not clash.
int main(void) {
  __asm__ goto ("jmp %l0" :::: a);
  return 1;
a:
  __asm__ goto ("jmp %l0" :::: b);
  return 2;
b:
  return 0;
}
