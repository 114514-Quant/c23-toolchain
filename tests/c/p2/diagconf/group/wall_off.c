// FEATURES: lang.diag.wall
// MODE: compile
// CFLAGS: -Wno-unused-variable
// NODIAG: warning:
// Without -Wall the unused-variable warning is off; -Wno-unused-variable
// keeps it off.
int f(void) { int unused_v; return 0; }
int main(void) { return f(); }
