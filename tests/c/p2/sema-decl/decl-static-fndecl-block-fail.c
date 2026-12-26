// FEATURES: lang.diag.syntax
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.1p6: a block-scope function declaration shall have no storage class
// other than extern (register variant).
void f(void) {
  register void h(void);
}
