// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// NODIAG: set but not used
// NODIAG: unused variable
int main(void) { int w = 0; w = 5; return w; }
