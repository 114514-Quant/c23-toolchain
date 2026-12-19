// FEATURES: lang.expr.cast lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// neg: struct to int cast violates 6.5.4p2 (type name shall specify scalar type)
struct S { int a; };
int main(void) { struct S s = { 1 }; int x = (int)s; return x; }
