// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// indirection on an int
int main(void) { int x = 1; return *x; }
