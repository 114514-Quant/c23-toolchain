// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// DIAG: warning: 'x' is used uninitialized \[-Wuninitialized\]
// NODIAG: may be used uninitialized
// Reading an automatic variable that was never assigned is a definite
// uninitialized use (-Wuninitialized, like GCC 13 at -O1 and above).
int f(void) {
  int x;
  return x;
}
int main(void) { return f() == 0; }
