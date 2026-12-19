// FEATURES: lang.decl.storage-extern
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.1p5: the declaration of a block-scope identifier with extern shall not include an initializer
int main(void) {
  extern int e = 1; /* constraint violation: extern with initializer */
  return e;
}
