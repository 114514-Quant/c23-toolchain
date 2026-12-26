// FEATURES: lang.type.bitint
// MODE: compile-fail
// ORACLE: none
// DIAG: inline asm operand of wide _BitInt is not supported
// An inline-asm operand of a wide _BitInt is rejected.
int main(void) {
  unsigned _BitInt(128) x = 0;
  __asm__("" : : "r"(x));
  return 0;
}
