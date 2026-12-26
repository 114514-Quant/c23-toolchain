// FEATURES: lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// NODIAG: statement with no effect
int main(void) { int x = 0; x = (x, 1); return x; }
