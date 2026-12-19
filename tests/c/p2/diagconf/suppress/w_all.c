// FEATURES: lang.diag.wno
// MODE: compile
// CFLAGS: -Wall -w
// NODIAG: warning:
// NODIAG: error:
// -w suppresses all warnings, including those enabled by -Wall.
int f(void) { int unused_v; return 0; }
int main(void) { return f(); }
