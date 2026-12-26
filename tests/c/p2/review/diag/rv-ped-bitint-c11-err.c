// FEATURES: lang.diag.pedantic lang.std.pedantic-c23
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// DIAG: error: .*_BitInt
_BitInt(32) x = 1;
int main(void) { return (int)x; }
