// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: warning: .* \[-Wreturn-local-addr\]
// A function returning the address of a local variable is diagnosed by
// default (onByDefault group) without failing the compilation.
int *f(void) { int x = 0; return &x; }
int main(void) { return f() == 0; }
