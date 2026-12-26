// FEATURES: lang.stmt.switch lang.diag.warning
// MODE: compile
// DIAG: warning: empty range specified
// GCC warns about an empty range (lo > hi) but still compiles the program.
int f(int x) { switch (x) { case 5 ... 2: return 1; } return 0; }
int main(void) { return f(0); }
