// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// struct as a while condition
struct S { int f; };
int main(void) { struct S s; while (s) { } return 0; }
