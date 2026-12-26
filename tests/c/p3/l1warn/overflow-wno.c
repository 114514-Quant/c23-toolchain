// FEATURES: lang.diag.warning lang.diag.options
// MODE: compile
// CFLAGS: -Wno-overflow
// NODIAG: warning:
// -Wno-overflow silences the constant integer overflow warning.
int main(void) {
  return 2147483647 + 1;
}
