// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// DIAG: unused variable 'v' \[-Wunused-variable\]
int main(void) { int v = 1; return 0; }
