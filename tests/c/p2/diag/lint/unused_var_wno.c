// FEATURES: lang.diag.warning lang.diag.wno lang.diag.unused
// MODE: compile
// CFLAGS: -Wall -Wno-unused-variable
// NODIAG: unused variable
int main(void) { int v = 1; return 0; }
