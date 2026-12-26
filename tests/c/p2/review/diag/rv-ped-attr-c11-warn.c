// FEATURES: lang.diag.pedantic lang.std.pedantic-c23
// MODE: compile
// CFLAGS: -std=c11 -pedantic
// DIAG: warning: .* \[-Wpedantic\]
[[deprecated]] int f(void) { return 1; }
int main(void) { return f(); }
