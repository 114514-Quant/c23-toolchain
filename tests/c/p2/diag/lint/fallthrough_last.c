// FEATURES: lang.diag.fallthrough lang.diag.wextra
// MODE: compile
// CFLAGS: -Wextra
// NODIAG: fall-through
int f(int v) { int r = 0; switch (v) { case 1: r = 1; break; case 2: r = 2; break; } return r; }
int main(void) { return f(1); }
