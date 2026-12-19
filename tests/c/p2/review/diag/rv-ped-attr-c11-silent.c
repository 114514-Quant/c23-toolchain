// FEATURES: lang.diag.pedantic lang.std.pedantic-c23
// MODE: compile
// CFLAGS: -std=c11
// NODIAG: warning:
// NODIAG: error:
[[deprecated]] int f(void) { return 1; }
int main(void) { return f(); }
