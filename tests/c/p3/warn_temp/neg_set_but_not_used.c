// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// DIAG: variable 'w' set but not used \[-Wunused-but-set-variable\]
// A variable assigned but never read must still be reported (negative case).
int main(void) { int w = 0; w = 5; return 0; }
