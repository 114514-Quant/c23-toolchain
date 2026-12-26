// FEATURES: lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: unused parameter 'p' \[-Wunused-parameter\]
// A genuinely unused parameter must still be reported (negative case).
int f(int p) { return 1; }
int main(void) { return f(2); }
