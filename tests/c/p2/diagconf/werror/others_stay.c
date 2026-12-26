// FEATURES: lang.diag.werror
// MODE: compile
// CFLAGS: -Wall -Werror=unused-variable
// DIAG: warning: .* \[-Wunused-but-set-variable\]
// -Werror=unused-variable promotes only that warning to an error; other
// warnings (here set-but-unused) stay warnings and the compile succeeds.
int f(void) { int set_but_unused; set_but_unused = 5; return 0; }
int main(void) { return f(); }
