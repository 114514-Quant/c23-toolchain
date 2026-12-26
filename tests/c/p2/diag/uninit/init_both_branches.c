// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// NODIAG: uninitialized
// Both branches assign the variable, so the use after the join is fine.
int f(int c) {
  int x;
  if (c)
    x = 1;
  else
    x = 2;
  return x;
}
int main(void) { return f(0) - 2; }
