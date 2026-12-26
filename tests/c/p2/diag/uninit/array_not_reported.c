// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// NODIAG: uninitialized
// Arrays are never reported (conservative: a partial assignment
// initializes some elements, and element-level tracking is out of scope
// for the simple flow analysis).
int f(void) {
  int a[4];
  a[0] = 1;
  return a[0] + a[1];
}
int main(void) { return f() - 1; }
