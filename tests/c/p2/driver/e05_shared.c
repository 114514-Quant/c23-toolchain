// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -shared
// NODIAG: .
// ORACLE: none
// -shared is accepted (it selects shared-object mode at link time; here it
// must simply not be rejected during compilation).
int add3(int a, int b, int c) {
  return a + b + c;
}
