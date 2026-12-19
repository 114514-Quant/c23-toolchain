// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// DIAG: warning: 'x' may be used uninitialized \[-Wmaybe-uninitialized\]
// NODIAG: is used uninitialized
// The variable is assigned only on one path of the branch, so a use after
// the join is a *possible* uninitialized use (-Wmaybe-uninitialized).
int f(int c) {
  int x;
  if (c)
    x = 1;
  return x;
}
int main(void) { return f(0); }
