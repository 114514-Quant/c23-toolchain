// FEATURES: lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// DIAG: variable 'd' set but not used \[-Wunused-but-set-variable\]
int main(void) { int d = 0; d++; return 0; }
