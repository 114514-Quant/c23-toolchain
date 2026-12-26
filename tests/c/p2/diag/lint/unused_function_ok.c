// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// NODIAG: defined but not used
static int used_helper(void) { return 1; }
int main(void) { return used_helper(); }
