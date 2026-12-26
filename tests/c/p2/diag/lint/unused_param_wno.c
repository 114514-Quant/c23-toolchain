// FEATURES: lang.diag.warning lang.diag.wno lang.diag.wextra
// MODE: compile
// CFLAGS: -Wextra -Wno-unused-parameter
// NODIAG: unused parameter
int f(int p) { return 1; }
int main(void) { return f(2); }
