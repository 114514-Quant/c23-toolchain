// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// shift by a pointer
int main(void) { int x = 1, *p = &x; return x << p; }
