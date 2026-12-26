// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// unary minus on a pointer
int main(void) { int *p; return (int)-p; }
