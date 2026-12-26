// FEATURES: lang.diag.sign-compare
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: comparison of 'int' and 'unsigned int' \[-Wsign-compare\]
// A genuine signed/unsigned comparison must still be reported (negative case).
int f(int a, unsigned b) { return a < b; }
int main(void) { return f(1, 2u); }
