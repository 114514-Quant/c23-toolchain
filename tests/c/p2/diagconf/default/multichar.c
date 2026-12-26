// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: warning: .* \[-Wmultichar\]
// A multi-character character constant is diagnosed by default
// (onByDefault group) without failing the compilation.
int main(void) { int c = 'ab'; return c; }
