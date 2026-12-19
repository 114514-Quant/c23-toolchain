// FEATURES: lang.diag.wno
// MODE: compile
// CFLAGS: -w
// NODIAG: warning:
// -w suppresses even the on-by-default warnings (here division by zero).
int main(void) { int x = 1 / 0; return x; }
