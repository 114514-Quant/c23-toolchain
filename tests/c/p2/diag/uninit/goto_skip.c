// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// DIAG: warning: 'x' may be used uninitialized \[-Wmaybe-uninitialized\]
// NODIAG: is used uninitialized
// A goto can jump over the assignment, so the use at the label is only
// a possible uninitialized use.
int f(int c) {
  int x;
  if (c)
    goto skip;
  x = 1;
skip:
  return x;
}
int main(void) { return f(0); }
