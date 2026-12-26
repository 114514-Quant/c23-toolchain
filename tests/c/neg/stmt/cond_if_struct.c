// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// struct as an if condition
struct S { int f; };
int main(void) { struct S s; if (s) { } return 0; }
