// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// indirection on a struct (not a pointer)
struct S { int f; };
int main(void) { struct S s; return *s; }
