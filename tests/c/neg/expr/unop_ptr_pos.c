// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// unary plus on a pointer
int main(void) { int *p; return (int)+p; }
