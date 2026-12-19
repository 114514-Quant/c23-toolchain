// FEATURES: lang.diag.unused lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: warning: .*\[-Wunused-variable\]
// DIAG: warning: .*\[-Wunused-but-set-variable\]
// DIAG: warning: .*\[-Wunused-parameter\]
// Several warnings at once (unused variable, unused parameter,
// set-but-unused variable); none of them is an error.
int f(int unused_p) { return 0; }
int main(void) { int unused_v; int set_but_unused; set_but_unused = 7; return f(1); }
