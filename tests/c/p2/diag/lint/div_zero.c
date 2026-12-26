// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: division by zero \[-Wdiv-by-zero\]
int main(void) { int x = 1 / 0; return x; }
