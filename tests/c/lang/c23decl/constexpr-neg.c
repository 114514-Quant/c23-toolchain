// FEATURES: lang.diag.constexpr
// MODE: compile-fail
// ORACLE: gcc
int main(void) {
  constexpr int k = 1;
  k = 2; /* constexpr objects are not modifiable */
  return 0;
}
