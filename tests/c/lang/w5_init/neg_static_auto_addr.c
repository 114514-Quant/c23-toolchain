// FEATURES: lang.init.static-address
// MODE: compile-fail
// ORACLE: any
// C23 6.7.10p4: a static-storage initializer must be constant; the address of
// an automatic object is not an address constant.
int main(void) {
  int x = 0;
  static int *p = &x; /* &x of an automatic object */
  return p != 0;
}
