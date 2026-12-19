// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.5.3 - the member name shall exist in the struct
struct S { int a; };
int main(void) { struct S s; return s.b; }
