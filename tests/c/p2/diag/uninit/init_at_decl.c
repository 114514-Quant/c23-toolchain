// FEATURES: lang.diag.uninitialized
// MODE: compile
// CFLAGS: -Wall -O2
// NODIAG: uninitialized
// Initialization at the declaration covers every path: no warning.
int f(int n) {
  int x = 5;
  if (n)
    x = 6;
  return x;
}
int main(void) { return f(0) - 5; }
