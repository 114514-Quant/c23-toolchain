// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// subscript on a struct
struct S { int f; };
int main(void) { struct S s; return s[0]; }
