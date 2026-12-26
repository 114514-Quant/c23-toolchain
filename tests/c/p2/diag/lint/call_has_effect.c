// FEATURES: lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// NODIAG: statement with no effect
int g(void);
int g(void) { return 1; }
int main(void) { g(); return 0; }
