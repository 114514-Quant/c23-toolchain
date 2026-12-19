// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: warning: integer overflow in expression .*-Woverflow
// -Woverflow is on by default: constant signed arithmetic that overflows warns.
int main(void) {
  return 2147483647 + 1;
}
