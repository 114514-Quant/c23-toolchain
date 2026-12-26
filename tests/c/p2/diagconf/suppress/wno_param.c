// FEATURES: lang.diag.wno
// MODE: compile
// CFLAGS: -Wextra -Wno-unused-parameter
// NODIAG: unused parameter
// -Wno-unused-parameter turns off just that warning; the compile
// succeeds with no diagnostics.
int f(int unused_p) { return 0; }
int main(void) { return f(1); }
