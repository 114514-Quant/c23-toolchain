// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// member access on a scalar
int main(void) { int x = 0; return x.f; }
