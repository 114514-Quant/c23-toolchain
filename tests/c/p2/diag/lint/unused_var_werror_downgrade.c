// FEATURES: lang.diag.warning lang.diag.werror lang.diag.wno
// MODE: compile
// CFLAGS: -Wall -Werror -Wno-error=unused-variable
// DIAG: warning: unused variable 'v' \[-Wunused-variable\]
// NODIAG: \[-Werror=unused-variable\]
int main(void) { int v = 1; return 0; }
