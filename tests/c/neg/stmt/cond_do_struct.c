// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// struct as a do-while condition
struct S { int f; };
int main(void) { struct S s; do { } while (s); return 0; }
