// FEATURES: lang.diag.wall lang.diag.wextra
// MODE: compile
// CFLAGS: -Wall
// DIAG: warning: .* \[-Wunused-variable\]
// NODIAG: unused parameter
// -Wall does not include -Wunused-parameter: the parameter is not
// diagnosed, the unused variable is.
int f(int unused_p) { int unused_v; return 0; }
int main(void) { return f(1); }
