// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// address of an rvalue
int main(void) { int x = 1; return (int)&(x + 1); }
