// FEATURES: lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// DIAG: variable 'c' set but not used \[-Wunused-but-set-variable\]
int main(void) { int c = 0; c += 1; return 0; }
