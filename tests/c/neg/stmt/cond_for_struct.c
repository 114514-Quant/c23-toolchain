// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// struct as a for condition
struct S { int f; };
int main(void) { struct S s; for (; s; ) { } return 0; }
