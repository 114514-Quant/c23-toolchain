// FEATURES: lang.diag.werror
// MODE: compile-fail
// CFLAGS: -Werror
// DIAG: error: .* \[-Werror=div-by-zero\]
// -Werror promotes the on-by-default division-by-zero warning to an
// error: the compile fails.
int main(void) { int x = 1 / 0; return x; }
