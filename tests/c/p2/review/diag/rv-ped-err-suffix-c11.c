// FEATURES: lang.diag.pedantic lang.std.pedantic-c23
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// DIAG: error: .*binary
int main(void) { return 0b101; }
