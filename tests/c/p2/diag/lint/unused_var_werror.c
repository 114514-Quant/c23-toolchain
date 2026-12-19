// FEATURES: lang.diag.warning lang.diag.werror lang.diag.unused
// MODE: compile-fail
// CFLAGS: -Werror=unused-variable
// DIAG: error: unused variable 'v' \[-Werror=unused-variable\]
int main(void) { int v = 1; return 0; }
