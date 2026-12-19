// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
struct S { int f; };
int main(void) { struct S s; return s == s; }
