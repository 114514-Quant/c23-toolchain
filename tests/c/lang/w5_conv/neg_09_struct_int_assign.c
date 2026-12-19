// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// neg: struct = int violates 6.5.16.1p1
struct S { int a; };
int main(void) { struct S s; s = 5; return 0; }
