// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// bitwise complement of a struct
struct S { int f; };
int main(void) { struct S s; return ~s; }
