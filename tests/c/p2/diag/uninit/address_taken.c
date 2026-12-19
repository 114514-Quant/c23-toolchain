// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// NODIAG: uninitialized
// Taking the address of a variable makes the analysis give up on it
// (conservative: no false positives), so no warning is emitted even
// though one path leaves it unassigned.
int f(int c) {
  int x;
  int *p = &x;
  if (c)
    *p = 1;
  return x;
}
int main(void) { return f(0); }
