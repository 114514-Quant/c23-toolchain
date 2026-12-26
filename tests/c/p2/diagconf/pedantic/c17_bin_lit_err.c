// FEATURES: lang.diag.pedantic lang.std.pedantic-c23
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
// DIAG: error: .*binary
// With -pedantic-errors in C17 mode the GNU extension is an error.
int main(void) { return 0b101; }
