// FEATURES: lang.diag.unused
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: variable 'i' set but not used \[-Wunused-but-set-variable\]
// A variable that is set but never read must still be reported (negative case).
int next(void);
int f(void) { int i; i = next(); return 0; }
int main(void) { return f(); }
