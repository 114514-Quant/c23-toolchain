// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -Wno-uninitialized -O2
// NODIAG: uninitialized
// -Wno-uninitialized turns the definite-use warning off (the variable is
// never assigned, but the diagnostic is suppressed).
int f(void) {
  int x;
  return x;
}
int main(void) { return f() == 0; }
