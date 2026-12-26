// FEATURES: lang.decl.auto
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.1p5: a declaration of an identifier with auto shall have an initializer
int main(void) {
  auto x; /* constraint violation: auto without initializer */
  return 0;
}
