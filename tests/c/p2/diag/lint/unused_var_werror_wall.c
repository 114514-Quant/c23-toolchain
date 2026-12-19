// FEATURES: lang.diag.warning lang.diag.werror lang.diag.unused
// MODE: compile-fail
// CFLAGS: -Wall -Werror
// DIAG: error: unused variable 'v'
int main(void) { int v = 1; return 0; }
