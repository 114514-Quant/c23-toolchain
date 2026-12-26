// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// DIAG: 'unused_helper' defined but not used \[-Wunused-function\]
static int unused_helper(void) { return 1; }
int main(void) { return 0; }
