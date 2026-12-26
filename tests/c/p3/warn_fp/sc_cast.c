// FEATURES: lang.diag.sign-compare
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wsign-compare
// -Wsign-compare must use the operand type after an explicit cast: (long)x is
// signed, so the comparison with a signed long is exact and no warning may fire.
int f(unsigned x, long y) { return (long)x < y; }
int main(void) { return f(1u, 2l); }
