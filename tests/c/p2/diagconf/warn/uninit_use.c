// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// DIAG: warning: .* \[-Wuninitialized\]
// Using an uninitialized automatic variable is diagnosed (the flow
// analysis needs -O1 or higher, like GCC).
int f(void) {
  int u;
  return u;
}
int main(void) { return f() == 0; }
