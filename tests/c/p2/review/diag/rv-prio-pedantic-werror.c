// FEATURES: lang.diag.pedantic lang.diag.werror lang.std.pedantic-c23
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic -Werror
// DIAG: error: .* \[-Werror=pedantic\]
[[deprecated]] int f(void) { return 1; }
int main(void) { return f(); }
