// FEATURES: lang.diag.warning lang.diag.wextra
// MODE: compile
// CFLAGS: -Wextra
// DIAG: parameter 'p' set but not used \[-Wunused-but-set-parameter\]
int f(int p) { p = 3; return 1; }
int main(void) { return f(2); }
