// FEATURES: lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: warning: .* \[-Wparentheses\]
// An assignment used as a truth value is diagnosed with -Wparentheses
// (enabled by -Wall); the compile still succeeds.
int main(void) {
  int x = 0;
  if (x = 5) return 1;
  return 0;
}
