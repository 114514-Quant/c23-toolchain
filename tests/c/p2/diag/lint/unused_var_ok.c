// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// NODIAG: unused variable
int main(void) { int v = 1; return v; }
