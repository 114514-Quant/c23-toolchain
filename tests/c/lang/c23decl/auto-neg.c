// FEATURES: lang.decl.auto
// MODE: compile-fail
// ORACLE: gcc
int main(void) {
  auto x; /* auto requires an initializer */
  return 0;
}
