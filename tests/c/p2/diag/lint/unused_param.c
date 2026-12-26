// FEATURES: lang.diag.warning lang.diag.wextra
// MODE: compile
// CFLAGS: -Wextra
// DIAG: unused parameter 'p' \[-Wunused-parameter\]
int f(int p) { return 1; }
int main(void) { return f(2); }
