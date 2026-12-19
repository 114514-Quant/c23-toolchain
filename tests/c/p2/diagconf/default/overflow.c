// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: warning: .* \[-Woverflow\]
// Signed integer overflow in a constant expression is diagnosed by
// default (onByDefault group) without failing the compilation.
int main(void) { int x = 2147483647 + 1; return x; }
