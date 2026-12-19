// FEATURES: lang.type.nullptr-t lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// neg: nullptr_t to int violates 6.5.16.1p1 (only pointer types and _Bool)
int main(void) { int x = nullptr; return x; }
