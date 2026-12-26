// FEATURES: lang.diag.warning lang.diag.wextra lang.gnu.builtins
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: warning
// The quiet-comparison builtins bind their arguments to synthetic '.Lcl'
// locals inside a statement expression: the arguments count as reads (no
// -Wunused-parameter) and the temporaries are never reported.
int f(float a, float b) { return __builtin_isgreater(a, b); }
int g(double a, double b) { return __builtin_isunordered(a, b); }
int h(long double a, long double b) { return __builtin_islessgreater(a, b); }
int main(void) { return f(1.0f, 2.0f) + g(1.0, 2.0) + h(1.0L, 2.0L); }
