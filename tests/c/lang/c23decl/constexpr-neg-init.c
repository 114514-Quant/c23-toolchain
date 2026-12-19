// FEATURES: lang.diag.constexpr
// MODE: compile-fail
// ORACLE: gcc
int main(void) {
  int x = 1;
  constexpr int k = x; /* initializer must be a constant expression */
  return 0;
}
