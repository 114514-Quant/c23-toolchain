// FEATURES: lang.diag.warning
// MODE: compile
// NODIAG: \[-Wdiv-by-zero\]
// NODIAG: \[-Wshift-count
int main(void) { int a = 1 / 2; int b = 1 << 3; return a + b; }
