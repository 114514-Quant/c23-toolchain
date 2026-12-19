// FEATURES: lang.diag.werror
// MODE: compile
// CFLAGS: -Werror
// NODIAG: warning:
// NODIAG: error:
// -Werror with a warning-free translation unit: the compile succeeds.
int main(void) { return 0; }
