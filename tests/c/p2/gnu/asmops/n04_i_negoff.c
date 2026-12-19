// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
// ORACLE: none
// "i" accepts &obj only with a non-negative constant
// offset; &g - 1 folds to a negative addend.
extern int g;
int main(void) {
  __asm__ ("" : : "i"(&g - 1));
  return 0;
}
