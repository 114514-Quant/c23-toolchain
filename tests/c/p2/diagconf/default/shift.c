// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: warning: .* \[-Wshift-count-overflow\]
// A shift count >= the width of the promoted left operand is diagnosed
// by default (onByDefault group) but does not fail the compilation.
int main(void) { int x = 1 << 32; return x; }
