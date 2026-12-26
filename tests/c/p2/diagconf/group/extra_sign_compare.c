// FEATURES: lang.diag.wextra lang.diag.sign-compare
// MODE: compile
// CFLAGS: -Wextra
// DIAG: warning: .* \[-Wsign-compare\]
// -Wextra enables -Wsign-compare: comparing a signed with an unsigned
// value.
int f(int a, unsigned b) { return a < b; }
int main(void) { return f(1, 2u); }
