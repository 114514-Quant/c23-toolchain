// FEATURES: lang.decl.array-declarator
// MODE: compile-fail
// ORACLE: any
// C23 6.7.6.2p1: an element type shall not be a function type (block scope).
int main(void) {
  int a[2](int);
  return 0;
}
