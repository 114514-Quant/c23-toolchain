// FEATURES: lang.diag.unused
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wunused-but-set-variable
// A variable whose value flows through an assignment expression is read:
// (i = next()) != 0 both sets and reads i.
int next(void);
int f(void) { int i, sum = 0; while ((i = next()) != 0) sum += i; return sum; }
int main(void) { return f(); }
