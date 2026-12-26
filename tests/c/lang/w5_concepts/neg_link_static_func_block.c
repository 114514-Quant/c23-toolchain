// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.7.1p6 - a block-scope function declaration shall have no storage class
// other than extern
void f(void) {
  static void g(void);
}
