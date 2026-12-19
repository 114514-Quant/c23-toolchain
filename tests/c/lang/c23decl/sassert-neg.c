// FEATURES: lang.diag.static-assert
// MODE: compile-fail
// ORACLE: any
int main(void) {
  _Static_assert(1 == 2, "one is not two");
  return 0;
}
