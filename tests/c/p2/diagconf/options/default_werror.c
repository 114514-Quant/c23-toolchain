// FEATURES: lang.diag.werror
// MODE: compile-fail
// CFLAGS: -Werror
// DIAG: error: .* \[-Werror=div-by-zero\]
// -Werror promotes an on-by-default warning (division by zero) to an
// error: the compile fails and the message carries [-Werror=...].
int main(void) { int x = 1 / 0; return x; }
