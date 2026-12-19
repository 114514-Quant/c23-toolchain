// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// assignment to an array member
struct S { int a[3]; };
int main(void) { struct S s, t; s.a = t.a; return 0; }
