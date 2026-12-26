// FEATURES: lang.gnu.asm-extended
// ORACLE: gcc
// asm goto: a conditional jump taken on the input value; the untaken label is not reached.
int main(void) {
  int x = 1;
  __asm__ goto ("testl %0, %0\n\tjne %l1" :: "r"(x) : : ok, no);
  return 3;
ok:
  return 0;
no:
  return 1;
}
