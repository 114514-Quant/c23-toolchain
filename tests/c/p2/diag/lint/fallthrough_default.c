// FEATURES: lang.diag.fallthrough lang.diag.wextra
// MODE: compile
// CFLAGS: -Wextra
// DIAG: unannotated fall-through between switch labels \[-Wimplicit-fallthrough\]
int f(int x) { int r = 0; switch (x) { case 1: r = 1; default: r = 2; } return r; }
int main(void) { return f(1); }
