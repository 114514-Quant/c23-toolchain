// FEATURES: lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// DIAG: warning: .* \[-Wunused-variable\]
// -Wall enables the unused-variable warning.
int f(void) { int unused_v; return 0; }
int main(void) { return f(); }
