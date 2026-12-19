// FEATURES: lang.diag.fatal-errors
// MODE: compile-fail
// DIAG: warning: .* \[-Wdiv-by-zero\]
// DIAG: error: .*undeclared
// A warning does not stop the compilation: the warning and the later
// error are both reported.
int main(void) { int x = 1 / 0; return undeclared_y; }
