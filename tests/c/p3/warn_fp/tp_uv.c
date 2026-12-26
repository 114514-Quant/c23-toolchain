// FEATURES: lang.diag.unused
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: statement with no effect \[-Wunused-value\]
// A statement whose expression has no effect must still be reported.
int f(void) { 1 + 2; return 0; }
int main(void) { return f(); }
