// MODE: compile-fail
// FEATURES: lang.gnu.asm-extended
// ORACLE: none
// gcc 13 accepts bit-field asm operands; this toolchain rejects them as
// unsupported.
struct S { int a : 3; int b : 5; };
int main(void) {
  struct S s = { 0, 0 };
  __asm__ ("" : "=r"(s.b));
  return 0;
}
