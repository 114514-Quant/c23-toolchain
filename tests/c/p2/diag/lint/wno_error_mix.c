// FEATURES: lang.diag.werror lang.diag.wno lang.diag.options
// MODE: compile
// CFLAGS: -Wall -Werror -Wno-error=unused-variable
// DIAG: warning: unused variable 'v' \[-Wunused-variable\]
// NODIAG: error:
int main(void) { int v = 1; return 0; }
