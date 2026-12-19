// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// NODIAG: uninitialized
// Plain assignment before the only use: no warning.
int f(int c) {
  int x;
  x = c + 1;
  return x;
}
int main(void) { return f(1) - 2; }
