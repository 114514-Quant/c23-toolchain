// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// member not in struct
struct S { int f; };
int main(void) { struct S s; return s.g; }
