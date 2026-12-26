// FEATURES: lang.diag.werror lang.diag.sign-compare
// MODE: compile-fail
// CFLAGS: -Werror=sign-compare
// DIAG: error: comparison of 'unsigned int' and 'int' \[-Werror=sign-compare\]
int f(unsigned a, int b) { return a > b; }
int main(void) { return f(1u, 2); }
