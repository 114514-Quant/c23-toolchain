// FEATURES: lang.diag.pedantic lang.std.pedantic-c23
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// DIAG: error: .*binary
// With -pedantic-errors the same GNU extension is an error.
int main(void) { return 0b101; }
