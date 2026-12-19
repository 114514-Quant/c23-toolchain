// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: warning: .* \[-Wdiv-by-zero\]
// Division of a constant by zero is diagnosed by default (onByDefault
// group) but does not fail the compilation.
int main(void) { int x = 1 / 0; return x; }
