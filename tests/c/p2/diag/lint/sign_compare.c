// FEATURES: lang.diag.warning lang.diag.sign-compare lang.diag.wextra
// MODE: compile
// CFLAGS: -Wextra
// DIAG: comparison of 'int' and 'unsigned int' \[-Wsign-compare\]
int f(int a, unsigned b) { return a < b; }
int main(void) { return f(1, 2u); }
