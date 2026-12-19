// FEATURES: lang.diag.syntax lang.diag.multi-error
// MODE: compile
// CFLAGS: -std=gnu11
// NODIAG: warning:
// NODIAG: error:
// GCC accepts `case lo ... hi` as a GNU extension in gnu modes; we must too.
int f(int x) {
  switch (x) {
  case 1 ... 5:
    return 0;
  default:
    return 1;
  }
}
int main(void) { return f(3); }
