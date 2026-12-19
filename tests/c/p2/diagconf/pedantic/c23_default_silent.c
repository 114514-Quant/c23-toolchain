// FEATURES: lang.diag.pedantic lang.std.c23-mode
// MODE: compile
// CFLAGS: -std=gnu23 -pedantic
// NODIAG: warning:
// NODIAG: error:
// ORACLE: none
// Binary constants are standard C23: no diagnostic even with -pedantic
// in the default (C23) dialect.
int main(void) { return 0b101; }
