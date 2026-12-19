// FEATURES: lang.diag.werror lang.diag.fallthrough
// MODE: compile-fail
// CFLAGS: -Werror=implicit-fallthrough
// DIAG: error: unannotated fall-through between switch labels
int f(int x) { int r = 0; switch (x) { case 1: r = 2; case 2: r = 3; break; } return r; }
int main(void) { return f(1); }
