// FEATURES: lang.diag.unused
// MODE: compile
// CFLAGS: -Wextra
// DIAG: warning: parameter 'set_but_unused_p' set but not used \[-Wunused-but-set-parameter\]
// -Wextra enables -Wunused-but-set-parameter.
int f(int set_but_unused_p) { set_but_unused_p = 5; return 0; }
int main(void) { return f(1); }
