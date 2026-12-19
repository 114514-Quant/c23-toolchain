// FEATURES: lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// NODIAG: defined but not used
int external_helper(void) { return 1; }
int main(void) { return 0; }
