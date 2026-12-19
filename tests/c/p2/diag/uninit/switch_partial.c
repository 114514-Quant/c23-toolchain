// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// DIAG: warning: 'x' may be used uninitialized \[-Wmaybe-uninitialized\]
// NODIAG: is used uninitialized
// Only some switch arms assign the variable, so the use after the switch
// is a possible uninitialized use.
int f(int c) {
  int x;
  switch (c) {
  case 0:
    x = 1;
    break;
  default:
    break;
  }
  return x;
}
int main(void) { return f(1); }
