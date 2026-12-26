// FEATURES: lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: unused variable 'v' \[-Wunused-variable\]
// A genuinely unused user variable must still be reported (negative case).
int main(void) { int v = 1; }
