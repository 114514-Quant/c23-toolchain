// FEATURES: lang.decl.storage-static
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.1p6: the address of an object declared with register shall not be taken
int main(void) {
  register int r = 1;
  int *p = &r; /* constraint violation: & of a register object */
  return *p;
}
