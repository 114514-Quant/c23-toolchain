// FEATURES: lang.diag.wextra
// MODE: compile
// CFLAGS: -Wextra
// DIAG: warning: unused parameter 'unused_p' \[-Wunused-parameter\]
// -Wextra enables -Wunused-parameter even without -Wall.
int f(int unused_p) { return 0; }
int main(void) { return f(1); }
