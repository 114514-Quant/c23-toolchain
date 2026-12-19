// FEATURES: lang.diag.werror lang.diag.unused
// MODE: compile-fail
// CFLAGS: -Werror=unused-value
// DIAG: error: statement with no effect
int main(void) { int x = 1; x; return x; }
