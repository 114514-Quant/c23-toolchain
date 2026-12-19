// FEATURES: lang.diag.wno lang.diag.werror
// MODE: compile
// CFLAGS: -Wall -Werror -Wno-error
// DIAG: warning: .* \[-Wunused-variable\]
// NODIAG: error:
// -Wno-error (without =flag) demotes every promoted warning back to a
// warning: the unused variable is diagnosed but the compile succeeds.
int f(void) { int unused_v; return 0; }
int main(void) { return f(); }
