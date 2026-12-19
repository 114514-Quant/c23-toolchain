// FEATURES: lang.diag.warning lang.diag.wextra
// MODE: compile
// CFLAGS: -Wextra
// NODIAG: unused parameter
int f(int p) { return p; }
int main(void) { return f(2); }
