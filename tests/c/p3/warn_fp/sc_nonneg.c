// FEATURES: lang.diag.sign-compare
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wsign-compare
// Operands known to be non-negative never convert to unsigned in a comparison:
// values of unsigned types narrower than int promote to a non-negative int.
int f(unsigned char c, unsigned short s, unsigned long n) { return c < n + s; }
int main(void) { return f(1, 2, 3); }
