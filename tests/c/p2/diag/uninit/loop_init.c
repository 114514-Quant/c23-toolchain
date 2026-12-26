// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// NODIAG: uninitialized
// The variable is initialized before the loop and only read inside it:
// no warning.
int f(int n) {
  int x = 0;
  for (int i = 0; i < n; i++)
    x = x + i;
  return x;
}
int main(void) { return f(3) - 3; }
