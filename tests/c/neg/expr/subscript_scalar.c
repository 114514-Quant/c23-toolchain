// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// subscript on a scalar
int main(void) { int x = 1; return x[0]; }
