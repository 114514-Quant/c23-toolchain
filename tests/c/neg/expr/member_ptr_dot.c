// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// member access with . on a pointer
struct S { int f; };
int main(void) { struct S *p; return p.f; }
