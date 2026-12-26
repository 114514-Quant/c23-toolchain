// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// DIAG: warning: 'x' may be used uninitialized \[-Wmaybe-uninitialized\]
// NODIAG: is used uninitialized
// A loop body may not run at all, so a variable assigned only inside the
// loop is possibly uninitialized at the use after the loop.
int f(int n) {
  int x;
  for (int i = 0; i < n; i++)
    x = 1;
  return x;
}
int main(void) { return f(0); }
