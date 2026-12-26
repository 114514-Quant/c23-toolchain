// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile-fail
// CFLAGS: -Wall -Werror=uninitialized -O2
// DIAG: error: .* \[-Werror=uninitialized\]
// -Werror=uninitialized promotes the warning to an error, so the compile
// fails and the diagnostic is rendered with [-Werror=uninitialized].
int f(void) {
  int x;
  return x;
}
int main(void) { return f() == 0; }
