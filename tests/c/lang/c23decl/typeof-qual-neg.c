// FEATURES: lang.decl.typeof
// MODE: compile-fail
// ORACLE: gcc
int main(void) {
  const int ci = 5;
  typeof(ci) x = 6;
  x = 7; /* x has type const int */
  return 0;
}
