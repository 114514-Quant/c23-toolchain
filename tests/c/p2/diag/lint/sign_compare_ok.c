// FEATURES: lang.diag.sign-compare lang.diag.wextra
// MODE: compile
// CFLAGS: -Wextra
// NODIAG: \[-Wsign-compare\]
int f(int a, unsigned b) { return a < 10 && b < 10u; }
int main(void) { return f(1, 2u); }
