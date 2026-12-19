// FEATURES: lang.std.c23-mode
// GCC accepts -O4 (and any -O<level>); c23cc's option parser rejects
// levels above 3, so a plain compile with -O4 fails.
// CFLAGS: -O4
// MODE: compile
int main(void) { return 0; }
